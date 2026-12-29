# Frama-C mocks of TAPI

ACSL contracts for the main TAPI functions. With them Frama-C/WP checks a
test without running it: that it

- releases what it creates, once, and in the right order (RPC servers, job
  factories, jobs, MI loggers), on every way to the cleanup;
- does not use an object after it is released or was not created;
- does not dereference `NULL` or use data of a call that failed;
- does not pass a descriptor of a failed call to the next one;
- has no undefined behaviour in its own code (`-wp-rte`).

A test is not changed: headers in `include/` have the names of the real ones,
include them with `#include_next` and add contracts to the real prototypes.
If a prototype in TE changes, Frama-C refuses the old contract.

## Usage

Headers of an installed TE are needed, with the generated `tarpc.h`:

    eval $(opam env)
    ./run.sh -i <build>/inst/default/include -c "-I<suite>/ts" <suite>/ts/test.c

`run.sh -h` lists the options. The exit status is 0 if everything is proved.
A goal that is not proved is named after the call and the violated condition:

    typed_cast_main_call_tapi_job_start_requires_not_released
    typed_cast_main_call_te_fc_test_end_requires_leaked_rpc_server

`Timeout` means "not proved", not "wrong": look at the code, then give the
provers more time with `WP_TIMEOUT`.

`run.sh -s` checks that contracts used by the test do not contradict each
other: from contradictory ones anything is proved. Run it after adding
contracts of your own.

`selftest.sh -i <include dir>` checks the mocks on `tests/`. Run it after any
change here: tests `good_*` have to be proved, and in each of `bad_*` only the
goal named in its header has to fail.

## An example

In `suites/selftest/ts/rpc/unistd/append.c`, with contracts added to the
function of its own suite, one goal of 42 is not proved:

    typed_cast_main_call_tapi_file_ta_unlink_fmt_requires

The cleanup uses `pco_iut->ta`, but if the environment has no `pco_iut`, the
test gets there with `NULL`.

## What is covered

| Header | What |
| --- | --- |
| `tapi_test.h`, `tapi_jmp.h`, `tapi_test_log.h` | start and end of a test, parameters, checks, verdicts, jumps |
| `tapi_env.h` | environment, RPC servers, addresses and interfaces from it |
| `rcf_rpc.h` | RPC servers, `RPC_AWAIT_ERROR()` |
| `tapi_rpc_unistd.h`, `tapi_rpc_socket.h` | calls on files, directories and sockets |
| `tapi_job.h`, `tapi_job_factory_rpc.h`, `tapi_job_factory_cfg.h` | jobs, channels and filters |
| `tapi_file.h` | files on Test Agents |
| `conf_api.h` | getting, setting, adding, deleting and finding instances |
| `te_mi_log.h` | MI measurements |
| `te_string.h`, `te_vector.h`, `te_bufs.h`, `te_alloc.h`, `tapi_mem.h` | strings, vectors, buffers, memory |
| `te_sleep.h`, `logger_api.h`, `te_log_stack.h` | delays and logs |

For any other function `run.sh` prints "No contract": WP guesses what it does,
so the result is not reliable until the function gets a contract.

## How jumps work

`CHECK_RC()`, `TEST_VERDICT()`, `rpc_*()` and others leave a test with
`longjmp()`, which WP does not support. Here a jump is `goto` to the cleanup.
As in TE, a jump from the cleanup itself does nothing. A jump from a function
defined before the test body does not return, so its caller sees only the case
of success.

## Limitations

- A loop needs `loop invariant` and `loop assigns`, a function called from
  `main()` needs a contract. Without them WP forgets what was known before.
- A jump out of a function is not seen in `main()`: what leaks only then is
  not found.
- `goto cleanup` in a test is refused, use `TEST_STOP`.
- Memory is not tracked: neither `free()` twice nor a leak is found. Strings
  over a buffer of the caller (`TE_STRING_BUF_INIT()`) are not supported.
- The contents of global variables and constant tables are not known to WP.
- `memset()` of a structure is not proved, initialise it instead.
- The memory model allows casts between pointers, because tests pass byte
  buffers as `void *`. If a test writes one object through pointers of
  different types, the result is not reliable; `WP_MODEL=Typed` is strict.
- WP counts memory in cells, not in bytes. For arrays of anything but
  bytes that come from `TE_ALLOC()` and the like, an access past the end is
  not found. What `rpc_read()` or `rpc_recv()` put into a variable that is
  not a byte buffer is not seen as a change of it.
- Formats are checked by the compiler, not here.
- Values from Test Agents are arbitrary: that a verdict is right is not
  proved.

Frama-C 33.0 has contradictory axioms on strings, `run.sh` replaces them with
corrected ones, so use it and not `frama-c` directly.
