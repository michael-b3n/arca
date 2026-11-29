# arca

[![CI](https://github.com/michael-b3n/arca/actions/workflows/ci.yml/badge.svg)](https://github.com/michael-b3n/arca/actions/workflows/ci.yml)
[![Coverage](https://codecov.io/gh/michael-b3n/arca/graph/badge.svg)](https://codecov.io/gh/michael-b3n/arca)

arca is a foundation for scriptable desktop applications in C++26. It provides what such an
application needs besides its own domain:

- settings that are validated and saved in a settings file
- Lua scripts that extend the application, with a cache that outlives the run and web requests
- logging, signals between objects, and work on the threads of the application

The QML module `ArcQml` binds these to a Qt Quick interface (settings, scripts and logs) and adds
controls, styles and shapes. The general helpers (type traits, math, string and enum utilities)
know no domain, code that belongs to one application stays in it.

## Libraries

Each area of `arcstd` is a folder and a namespace. The areas form six libraries, each links the ones
it builds on, so a project takes only what it uses:

```
core ─┬─ io
      └─ setting ── lua ─┬─ cache
                         └─ web
```

| Library | Areas | Main components | Third party |
|---|---|---|---|
| `arca::core` | `util`, `meta`, `math`, `signal`, `execution`, `system` | `log`, `exception`, `enum`; `signal::adapter` and `queued_connections`; the interfaces `execution::scope` and `scope_factory` | spdlog, magic_enum, Boost |
| `arca::io` | `io` | `csv_reader`, `zip_file_reader` | libzip, rapidcsv |
| `arca::setting` | `setting` | `setting_store` owns the settings and saves them, `setting` and its validators | Boost.PropertyTree |
| `arca::lua` | `lua` | `lua_engine` runs the bundled and the user scripts, `value` and `value_cast` convert between C++ and Lua | Lua, sol2 |
| `arca::cache` | `cache` | `cache_store` keeps text values of the scripts beyond the run, `cache.get` in Lua | SQLite |
| `arca::web` | `web` | `web_fetcher` fetches web pages for the scripts, `web.fetch` in Lua | libcurl, Boost.URL |
| `arca::arcstd` | all | all libraries above | |

Headers are included as `<arcstd/<area>/...>`. Only the Boost headers and magic_enum reach the
public headers, the other third party libraries stay inside the libraries. Private headers lie in
the `detail` folder of their area. They are not installed, and without `ARCSTD_INTERNAL`, which
only arcstd and its private tests define, they stop the compile: a project that builds arca from
its sources sees them on its include path too.

## Use in a project

As a subdirectory, e.g. a git submodule:

```cmake
add_subdirectory(arca)
target_link_libraries(app PRIVATE arca::lua ArcQmlplugin)
```

Or installed:

```cmake
find_package(arca REQUIRED)
target_link_libraries(app PRIVATE arca::lua)
```

The other targets are not installed:

| Target | What it is |
|---|---|
| `ArcQml` | static library of the QML module `ArcQml`: its C++ types, controls, styles and shapes; links `arca::lua` and Qt Quick |
| `ArcQmlplugin` | static plugin of the module, an application links it so QML finds `import ArcQml` |
| `arcstd_test_utils` | test helpers of `arcstd_test/test_utils`, also for the tests of projects on arca, e.g. `"test_utils/temp_folder.hpp"` |

### Threads

arcstd runs no threads of its own. Work goes into an `execution::scope`, which the application
implements on its execution library, e.g. std::execution, and hands out through its
`execution::scope_factory`. `signal::queued_connections` and the types of ArcQml take the factory
in their constructor and make a scope of their own, which they stop before what the work uses goes.

A scope runs its work on another thread, gives an exception of the work to the error handler, drops
the work launched after a stop or not started by then, and waits for the running work when it
stops or is destroyed. With std::execution it is a `counting_scope`:

```cpp
class parallel_scope final : public arcstd::execution::scope
{
  std::execution::counting_scope scope_;

public:
  ~parallel_scope() noexcept override { stop(); }

  auto launch(work_type work, error_handler_type on_error) -> void override
  {
    namespace ex = std::execution;
    ex::spawn(
      ex::schedule(ex::get_parallel_scheduler()) | ex::then(std::move(work)) |
        ex::upon_error([on_error = std::move(on_error)](std::exception_ptr e) mutable noexcept
                       { if(on_error) on_error(e); }),
      scope_.get_token());
  }

  auto stop() noexcept -> void override
  {
    scope_.request_stop();
    std::this_thread::sync_wait(scope_.join());
  }
};
```

The factory outlives the scopes it made. A thread pool kept in a static of a DLL hangs the process
at its end, Windows ends the threads before it destroys the statics of a DLL: there, the pool
belongs to an object that `main` destroys. The tests of arca run their work on
`test_utils::thread_scope_factory`.

### Linking

| Option | Default | Effect |
|---|---|---|
| `BUILD_SHARED_LIBS` | `OFF` | build the libraries as DLLs |
| `ARCA_SHARED_LIBS` | not set | the same for arca alone, in a project that includes it |
| `ARCA_STATIC_DEPENDENCIES` | `OFF` | take the static libraries of the third party libraries |
| `ARCA_BUILD_TESTS` | on as top level project | build the tests and `arcstd_test_utils` |
| `ARCA_INSTALL` | on as top level project | install the libraries as the CMake package `arca` |
| `ARCA_COVERAGE` | `OFF` | instrument arcstd and its tests for coverage, see `gcc-coverage` |

A DLL (`libarcstd_<name>.dll`) exports the public classes and functions only, its third party
libraries stay inside. The application ships the DLLs beside itself, `install` puts them in `bin`.

A static library passes its third party libraries on to the link of the application. By default
those are the DLLs of MSYS2, as is the C++ runtime of MinGW, and the application ships them as well.
For a single executable, build arca static with `ARCA_STATIC_DEPENDENCIES=ON` and link the
application with `-static`: it then loads DLLs of Windows only. An installed arca keeps these
choices. A static ArcQml needs a static Qt for that.

Keep the C++ runtime a DLL in any other case: next to the C++ DLLs of arca, Qt or spdlog, a static
copy of the runtime ends the program once an exception passes between them.

`configure_embedded_scripts` of `tools/cmake` compiles Lua scripts into a library with `#embed`.

## Development

Setup: [doc/setup_ide.md](doc/setup_ide.md). In the MSYS2 UCRT64 shell:

```
cmake --preset gcc-release --fresh
cmake --build --preset gcc-release
ctest --preset gcc-release
```

| Preset | Builds |
|---|---|
| `gcc-debug`, `gcc-release`, `clang-debug`, `clang-release` | static libraries |
| `gcc-release-shared` | the libraries as DLLs |
| `gcc-release-static` | static libraries, tests linked with `-static`, which check that they load DLLs of Windows only |
| `gcc-coverage` | debug build with coverage, `gcovr` in the repository root then reports the lines of arcstd the tests run, CI sends it to Codecov |

All presets build into `build`, with the executables and DLLs in `build/bin`; `--fresh` replaces the
configuration of the previous preset. The target `install` installs into `install/<preset>`, the
target `all_verify_interface_header_sets` compiles each public header on its own.

| Test target | Tests | Left out of |
|---|---|---|
| `arcstd_test` | the public headers, built like a project on arca | |
| `arcstd_private_test` | the internals in `arcstd_test/private`, with the private headers | the shared build, its DLLs export no internals |
| `arcqml_test` | the C++ types of ArcQml that need no window, under a `QCoreApplication` | the static and coverage builds |

A test file tests one object and lies at the path of its source: `arcstd_test/io/csv_reader.cpp`
tests `arcstd/io/csv_reader.hpp`. A test is named `<object>_<what it does>`, e.g.
`csv_reader_reads_a_file`, a type of ArcQml keeps its name, e.g.
`SettingBinding_binds_the_value_to_the_setting`, and its tag is its area, e.g. `[io]`. Cases share a
setup in a `SECTION`, a test of several types is a `TEMPLATE_LIST_TEST_CASE`, and a check that
throws names the exception with `CHECK_THROWS_AS`.

## License

[MIT](LICENSE)
