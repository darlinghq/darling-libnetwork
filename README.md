# libnetwork

An open-source reimplementation of Apple's libnetwork, the library with the `nw_*` C API, for [Darling](https://github.com/darlinghq/darling). It's installed as `/usr/lib/libnetwork.dylib`, and Darling's `Network.framework` re-exports it.

Not all of it is implemented. Set `STUB_VERBOSE` in a program's environment to print the stub functions that it calls.

| Path | Contents |
|---|---|
| `src/nw`, `include/nw` | The library and its headers |
| `submodules/network_cmds` | Link to Darling's `src/external/network_cmds`, for MPTCP |
| `tests` | Tests |

## Building

This repository is built as part of Darling, where it's the `src/external/libnetwork` submodule. It links to Darling's Security framework and LibreSSL. See the [build instructions](https://docs.darlinghq.org/build-instructions.html).

## Testing

There's no test target. The C and Objective-C programs in `tests` are built by hand against `include` and the library, and run with `darling shell`. Most have a header comment that says what they check, and [default-content-contexts.md](tests/default-content-contexts.md) shows how to run one.

`tests/nw-oracle-test.sh` runs on macOS and compares parts of this library with Apple's. See [its README](tests/nw-oracle-README.md).

## Contributing

See [Contributing](https://docs.darlinghq.org/contributing/index.html) for how to submit a pull request.

## License

Darling's libnetwork is released under the GPL. For more information, refer to [LICENSE](LICENSE).
