[SPDX-License-Identifier: Apache-2.0]::
[Copyright (C) 2004-2023 OKTET Labs Ltd. All rights reserved.]::
[Copyright (C) 2026 Interpretica, Unipessoal Lda. All rights reserved.]::

<p align="center"><img src=".github/assets/banner.jpg" alt="Test Environment" width="100%"></p>

<p align="center">
<a href="https://github.com/interpretica-io/test-environment"><img src="https://img.shields.io/badge/language-C-00599C?logo=c&logoColor=white" alt="Language"></a>
<a href="https://github.com/interpretica-io/test-environment"><img src="https://img.shields.io/badge/platform-linux%20%7C%20macos-informational" alt="Platform"></a>
<a href="LICENSE"><img src="https://img.shields.io/badge/license-Apache--2.0-blue" alt="License"></a>
</p>

Test Environment (TE) is a framework for building automated test suites for
networked systems. It gives a suite its engine — the builder, configurator,
logger, tester and the RCF that drives remote Test Agents — so the suite only
describes the configuration and the tests, and the tests drive the device under
test through those agents. OKTET Labs created it; this repository is
Interpretica's fork, and it builds and runs on Linux and natively on macOS.

## Documentation

The documentation is built with the `./gen_docs` script in the top directory:

```sh
export DOXYREST_PREFIX=<path-to-doxyrest>
./gen_docs
```

It produces a single HTML site under `doc/generated/html/` combining two
sources:

1. Hand-written guides in `doc/sphinx/` — architecture, the user guide, the
   test suite guide and the per-subsystem pages.

2. API reference generated from the Doxygen comments in the sources.

Doxygen warnings are collected in `./doxygen.warn`. Some pictures require
`ditaa` to be installed. Run `./gen_docs -c` to check the sources for Doxygen
errors without generating anything; see `./gen_docs -h` for the other options.

`doc/` also holds reference material that is not part of the generated site:
the configuration model in `doc/cm/`, XML schemas in `doc/xsd/` and ASN.1
definitions in `doc/ndn/`.

## Build

Details of building TE can be found in the generated documentation. First set
the base directory:

```sh
export TE_BASE=<TE SOURCES DIR>
```

To build standalone TE, without an external test suite, run `./dispatcher.sh`
and wait until the build is complete. To build a test suite instead, go to the
suite directory and run `./run.sh`, which does the same work as `dispatcher.sh`
and also builds the suite's own libraries and tests.

Dependencies are detailed in the TE build and test suite documentation.

### External libraries

Prebuilt external libraries can be requested with the `TE_EXT_LIBS` macro in
`builder.conf` (see comments in `engine/builder/builder.m4`). The build then
downloads each of them over HTTP from the server named by the `TE_EXT_LIBS`
environment variable, which you are expected to point at a host of your own.
It defaults to an OKTET Labs host that is not reachable from outside.

The archives are looked up in `${TE_EXT_LIBS}/<platform>`, where `<platform>`
is the second argument of the `TE_EXT_LIBS` macro, e.g.,
`${TE_EXT_LIBS}/i686-pc-linux-gnu`. Libraries are `*.tgz` archives that contain
`lib/` and `include/` directories, and they are unpacked to the installation
directory of the matching platform.

### BASH completion

To use BASH completion with the TE scripts, add this line to your
`~/.bash_completion` file, or any place that is sourced for completion:

```sh
complete -F _configure_func $default ./dispatcher.sh ./run.sh
```

## Upstream

This is Interpretica's fork of
[ts-factory/test-environment](https://github.com/ts-factory/test-environment).
OKTET Labs and the upstream contributors wrote the original code and keep their
copyright. Interpretica's changes are marked in the file headers and in the git
history, and we send fixes upstream where they fit.

## License

TE is distributed under [Apache-2.0](LICENSE). A few vendored files carry other
licenses, each recorded in its own `LICENSE-*` file and in the file's own SPDX
header.
