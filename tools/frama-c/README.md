# Frama-C mocks of TAPI

ACSL contracts for the main TAPI functions. With them Frama-C/WP checks a
test without running it: that it

- releases what it creates, once, and in the right order (RPC servers, job
  factories, jobs, MI loggers), on every way to the cleanup;
- does not use an object after it is released or was not created;
- does not dereference `NULL` or use data of a call that failed;
- does not pass a descriptor of a failed call to the next one;
- has no undefined behaviour in its own code (`-wp-rte`);
- returns success only from `TEST_SUCCESS`.

With annotations in the test it also proves that the verdict is right, see
below.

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

If a function without a contract is called, the check fails: WP guesses what
it does, and the guess may be wrong. Write a contract in a header of your own
and add it with `-c "-include my_contracts.h"`.

`run.sh -s` checks that every verdict can be reached and that contracts do
not contradict each other: from contradictory ones anything is proved. Run it
for every test that is proved.

### A whole test suite

Nothing is proved when a suite is built or run as usual. To prove its tests
instead of running them, add `--verify-only` to the options of `run.sh` of
the suite or of `dispatcher.sh`:

    ./run.sh --verify-only
    ./run.sh --verify-only --tester-run=ts/tad/ipstack

TE is built first, as its headers are needed; with `--no-builder` the
installed ones are used. Test Agents are not started. Only tests with
annotations are proved, the number of others is printed. A test which says what
its verdicts mean is checked with `-v` and `-s`, any other without them.
Logs are in `verify_logs`. The exit status is 2 if something is not proved
and 1 if nothing could be checked.

Paths in `--tester-run` are of directories: a package of another name than its
directory is not found. `--verify-jobs=<num>` limits the number of functions
proved at a time. Flags like `-include my_contracts.h` are passed in
`TE_VERIFY_CPPFLAGS`.

`verify.sh` does the same without the dispatcher. It proves every function
on its own, and annotated functions in headers of the suite, too. What is not
proved in time is tried again at the end with four times more of it. If a test
needs `-t`, say so in a line of the test, for all its functions or for some:

    /* frama-c: -t */
    /* frama-c: -t register_methods */

### Tests of the mocks

`selftest.sh -i <include dir>` checks the mocks on `tests/`. Run it after any
change here: tests `good_*` have to be proved, and in each of `bad_*` only the
goal named in its header has to fail; in `dead_*` a verdict cannot be reached.

Goals that are not proved at once are tried again for every way through the
test: "Proved way by way" is as good as proved.

## Correct verdicts

What a test is to check only its author knows, so it is to be written down in
ACSL. These are comments, the test is built as before:

    if (!te_compare_bufs(data, SIZE, 2, buf, SIZE * 2, TE_LL_ERROR))
    {
        /*@ assert defect: !te_fc_same_bytes(data, SIZE, 2, buf); */
        TEST_VERDICT("The data differ");
    }

    /*@ assert objective: te_fc_same_bytes(data, SIZE, 2, buf); */
    TEST_SUCCESS;

`run.sh -v` refuses a test with `TEST_SUCCESS` without `assert objective` or
with `TEST_VERDICT`/`TEST_FAIL` without `assert defect` right before it.
If all is proved, then for any behaviour of the Test Agent:

- there is no false pass: a passed test has seen what `objective` says;
- there is no false verdict: it is given only if there is a `defect`.

Write the objective from the description of the test and not from its code,
or it only repeats the mistakes of the code. Keep a value that is overwritten
later with `//@ ghost int first = value;`. Braces around the verdict are
necessary. A function that gives verdicts needs a contract with what is true
after it. Only the given file is checked: functions in headers of the suite
are to be named with `-f`, and their verdicts are not looked for by `-v`.

Annotations may be inside macros of the test, but the preprocessor does not
replace parameters of the macro there: use local variables.

Useful in annotations: `te_fc_same_bytes(exp, exp_len, copies, buf)`,
`te_fc_same_str(s1, s2)` (what `strcmp()` compares), `te_fc_error(rc)` (use it
and not `TE_RC_GET_ERROR()`: there is no overflow in annotations, so macros with
`~0` mean something else there).

What is true only for parameters from `package.xml` is written down as
`/*@ admit params: 0 < size <= length; */`. It is not proved, so nothing but
parameters should be there.

## Examples

All tests of `suites/selftest/ts` with verdicts are proved with `-v`:

    ./verify.sh -i <include dir> <suite>/ts tools/json
    ./run.sh -v -i <include dir> -c "-I<dir of the test> -I<suite>/ts" <test.c>

With `run.sh` most take a minute or two without `-t`. Exceptions:

- `tc_actualize_sub`, `tc_actualize_root`, `tc_actualize_star` and
  `tc_invalidate` from `tapi/cache`, `compound_list` and `compound_override`
  from `minimal`, and `base64`, `netaddr`, `string`, `str_compare_versions`,
  `hexdump`, `readlink` and `scandir` from `tools` need `-t`. Try without it
  first: `lines` is proved in minutes, but not in an hour with `-t`;
- `tc_actualize_indirect` is proved in two steps: without `-t` all but two
  goals of `register_methods`, and then this function with
  `-t -f register_methods`;
- `single_filter` and `stress` from `tapi/job/filters`, `truncate` and
  `file_get_growing` from `tapi/file`, `substrings` from
  `tools`, tests of `tad/atm` and of tools with two job factories take from
  five to fifteen minutes: several goals are proved way by way;
- `json` and `compound` from `tools`, `rs_threads_sr` from `rpc/server`,
  `ip4_send_icmp_error_udp` from `tad/ipstack` and tests of `trex` and
  `ctorrent` are proved function by function with `-f`: each one takes less
  than a minute, `main()` may take ten.

Tests without verdicts, like prologues, are checked without `-v`: that their
calls are right and nothing leaks.

Functions in headers of these suites, like `set_checksum` in `ipstack_ts.h`,
`open_tcp_connection` and `check_socket_data` in `ipstack_tcp.h`, are proved
with `-f`.

## What is covered

| Header | What |
| --- | --- |
| `tapi_test.h`, `tapi_jmp.h`, `tapi_test_log.h` | start and end of a test, parameters, checks, verdicts, jumps |
| `tapi_env.h` | environment, RPC servers, addresses and interfaces from it |
| `rcf_rpc.h` | RPC servers, `RPC_AWAIT_ERROR()` |
| `tapi_rpc_unistd.h`, `tapi_rpc_socket.h` | calls on files, directories and sockets |
| `tapi_job.h`, `tapi_job_factory_rpc.h`, `tapi_job_factory_cfg.h` | jobs, channels and filters |
| `rcf_api.h` | sessions and list of Test Agents |
| `tapi_rpc_dirent.h` | directories over RPC |
| `tapi_file.h`, `tapi_cfg_base.h` | files on Test Agents, their directories |
| `tapi_cfg_vm.h` | virtual machines, only configuration |
| `te_file.h` | files of the Engine |
| `conf_api.h`, `tapi_cfg.h` | getting, setting, adding, deleting and finding instances, backups, users |
| `tapi_cache.h` | cache, with functions called back |
| `tapi_cfg_net.h` | setting up networks in prologues |
| `tapi_cfg_dcbx.h`, `tapi_cfg_block.h` | DCBX mode, loop devices |
| `tapi_tad.h`, `tapi_socket.h`, `tapi_atm.h` | CSAPs, with functions called back for packets |
| `te_sockaddr.h` | addresses: from a string, comparison, printing |
| `te_mi_log.h` | MI measurements |
| `te_string.h`, `te_str.h`, `te_kvpair.h`, `te_vector.h`, `te_bufs.h`, `te_alloc.h`, `tapi_mem.h` | strings, pairs, vectors, buffers, memory |
| `te_rand.h` | random numbers with the given divisor |
| `te_tree.h` | trees, with functions called back for nodes |
| `te_expand.h` | parameters in strings, from key-value pairs |
| `te_timer.h` | timers |
| `te_json.h`, `te_numeric.h`, `te_compound.h` | JSON, conversions of numbers, compound values |
| `tapi_job_opt.h` | building of command lines |
| `tapi_cfg_pci.h`, `tapi_cfg_memory.h`, `tapi_cfg_nginx.h` | PCI devices, memory, nginx |
| `tapi_nptcp.h`, `tapi_haproxy.h`, `tapi_fio.h`, `tapi_performance.h`, `tapi_wrk.h`, `tapi_trex.h`, `tapi_memcached.h`, `tapi_memtier.h`, `tapi_memaslap.h`, `tapi_redis_srv.h`, `tapi_redis_benchmark.h`, `tapi_bttrack.h`, `tapi_ctorrent.h`, `tapi_dns_unbound.h`, `tapi_dcb.h` | tools run as jobs |
| `tapi_upnp.h` | UPnP control point, with functions called over RPC |
| `te_sleep.h`, `logger_api.h`, `te_log_stack.h` | delays and logs |

## How jumps work

`CHECK_RC()`, `TEST_VERDICT()`, `rpc_*()` and others leave a test with
`longjmp()`, which WP does not support. Here a jump is `goto` to the cleanup.
As in TE, a jump from the cleanup itself does nothing. A jump from a function
defined before the test body does not return, so its caller sees only the case
of success.

## Writing large tests

Every check is one more way to the cleanup, so a long `main()` is what provers
get lost in. Move its parts to functions with contracts and keep the objective
in `main()`: a ghost counter of passed checks tells that all of them are done.

    //@ ghost int te_fc_checked;

    /*@ requires te_fc_jump == 0 && te_fc_checked < INT_MAX;
        assigns te_fc_jump, te_fc_checked;
        ensures te_fc_jump == 0;
        ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */

Say at `cleanup` what is still to be released, see `np_with_destroy`:

    /*@ assert owned: (factory == \null || te_fc_factories_live(factory)) &&
          te_fc_factories_owed == (factory == \null ? 0 : 1); */

With two objects of one kind repeat it after the first is released.
If provers still lose a factory, tell them which one it is: they have to know
that it is not a job, `te_fc_factory_nth(factory, 0)`. If an application is
lost when another one is destroyed, say `te_fc_app_nth(app, 0)`. For the same
reason a function which gets a pointer and writes to static data has to demand
that they are `\separated()`.

Put big options and reports to static variables rather than to `main()`, and
set them after `TEST_START`.

Compare `double` in annotations with `\gt_double()` and the like: `>` is for
real numbers there, so it is another thing if a value is not a number.

The places that a loop assigns are found out after the loop. If one of them
goes through a pointer which is in memory, like `ctx->dest->ptr`, name the
pointer with `\at(ctx->dest, Pre)`, see `te_fc_json_loop_assigns`.

When a block ends, its variables are gone, and WP does not know that strings
made in the block were not there. So free a string in the function which uses
it rather than keep it for the next one.

What a function of a thread demands is to be asserted before
`pthread_create()`, see `rs_threads_sr`.

## Writing mocks

Include another mock as `<header.h>`: GCC looks for `"header.h"` in the
directory of the mock first, and then `#include_next` skips the real one.
WP does not support unions, so `te_json.h` and `tapi_dcb.h` turn them into
structures: it is right as long as one field of a union is used. An inline
function of TE without a contract stops WP: rename it while the header is
included and declare one with a contract.
If a pointer may be `NULL`, `assigns *ptr` spoils what is known about other
memory, write `assigns ptr[0 .. (ptr == \null ? -1 : 0)]`. A macro with a
statement expression, like `TE_RC()`, right in `return` inside `switch` cannot
be proved: return after the `switch`.

## Tests of the library itself

A contract must not promise what the test checks: then the test is proved
whatever the function does. Contracts in `te_timer.h` only say what memory is
changed, so a test of timers has to check every result. `run.sh -s` helps to
find such a promise: a verdict cannot be reached because of it.

## Tests which check nothing

Demos and prologues give no verdicts, so there is no objective to prove. They
are proved without `-v`: they do not break contracts of the functions they
call and have no undefined behaviour, but no more is known about them. These
are `vm` from `suites/selftest/ts/cs`, `default_args`,
`env`, `artifact`, `helloworld` and `verdict` from `suites/selftest/ts/minimal`,
`helloworld` from `suites/selftest/ts/expansion`, `steps` from
`suites/selftest/ts/tools`, `test_inner`, `test_in_new_pkg`,
`test_intersect`, `test_mixed`, `test_override` and `test_superset` from
`suites/selftest/ts/trc/distributed`, `prologue` and `epilogue` from
`suites/selftest/ts/tapi/job`, and prologues of `tapi/cache`, `tapi/dns`,
`tapi/tool`, `tad` and `rpc/server`. `start` and `prefix` from
`suites/selftest/ts/apps/nginx` only check that commands do not fail.

`mi_meas_line_graph`, `mi_meas_highrange` and `mi_meas_multipliers` from
`suites/selftest/ts/minimal` are such demos, too; the last one needs `-t`.

## Limitations

- Contents of constant tables and string literals is known only with `-t`, which makes a proof
  several times longer. The values of the index are to be named, too:
  `/*@ assert rows: i == 0 || i == 1; */`.
- WP of Frama-C 33 takes characters of literals for zeros if it uses contents
  of constants without `-wp-literals`. `-t` turns both on, do not use
  `-wp-init-const`, which is the default of Frama-C, alone.
- Files with literals which have bytes from `0x80` are refused with `-t`: WP
  takes such bytes for negative ones, but `char` is unsigned here, so anything
  could be proved. Say with `admit table` that entries of a constant table are
  strings, see `make_bufs` and `tc_invalidate_all`, or with `admit literal`
  that a literal is one if `-t` takes hours, see `process_output`. In `key`
  the table is not constant: every loop is proved to keep its names, but that
  they are kept at `cleanup` is admitted. In `compare_bufs` it is admitted
  that two buffers in the heap do not overlap. There is no other use of `admit`
  besides parameters.
- A destructor of elements of vectors and rings is not known to the mocks. If
  it changes something, define `TE_FC_VEC_DESTROY()` in the test, see
  `vector_mem` and `rings`. Without it a proof is wrong. Most often `-s`
  finds it: some verdicts are out of reach then.
- In a large test provers do not see that a literal is a string. Call
  `//@ ghost te_fc_literal(name, length);` before it is used: it is proved in
  the self-test and not trusted. Ask for `te_fc_str()` rather than for
  `valid_read_string()` where the length does not matter.
- Values which are not numbers are not errors, as in C. A comparison with one
  is false, so a test has to check `!(diff <= max)` and not `diff > max`, see
  `units`. WP does not know hexadecimal constants of `float.h` in
  annotations: put them into a variable.
- A test of a function has to use a mock of it that promises nothing, see how
  `compare_bufs` replaces `te_compare_bufs()`. It is proved there, too, that
  what is expected is right: buffers which should differ really do.
- `TE_RC_GET_ERROR()` is signed here and unsigned in TE. Do not change types in
  a test because of it, cast in the annotation, see `resolvepath`.
- A local array like `char s[] = "..."` makes WP forget other strings. Use a
  pointer to the literal if it is not changed.
- A loop needs `loop invariant` and `loop assigns`, a function called from
  `main()` needs a contract. Without them WP forgets what was known before.
- Functions called back are known only for `tapi_cache.h`,
  `te_string_process_lines()`, `te_file_scandir()`, `cfg_oid_dispatch()` and
  `tapi_cfg_changed_process_regions()`. All but `cfg_oid_dispatch()` call the
  function themselves, like `tapi_cache_find()`.
  `tapi_cache_find()` calls the function itself, see `TE_FC_CB_INVARIANT`.
  `tapi_cache_actualize()` does not know what was registered: that these
  functions do not change variables of the test is promised by the test, see
  `TE_FC_CB_READ_ONLY`, and is to be checked by reading their contracts.
- A jump out of a function is not seen in `main()`: what leaks only then is
  not found.
- A function defined before `main()` and called from the cleanup is proved as if
  a jump leaves it, but there it goes on: check the results of calls in it.
- `goto cleanup` in a test is refused, use `TEST_STOP`.
- Memory is not tracked: neither a leak nor `free()` twice nor use of memory
  after it is found. Build the test with warnings and run it, too. Strings
  over a buffer of the caller (`TE_STRING_BUF_INIT()`) are not supported.
- The contents of global variables and constant tables are not known to WP.
- Contracts are trusted: that TAPI does what they say is not proved. Those of
  the main calls on files, strings, jobs and RPC servers were compared with the
  code by reading it, the others were not. If TAPI is changed, compare again.
- Calls that do not wait for the result (`RCF_RPC_CALL`, `RCF_RPC_WAIT`) are not
  described, a test with them is refused.
- `char` is unsigned here, so that it is the same as `uint8_t` for WP.
- WP keeps values of other types apart. TAPI and `memcpy()` are fine, but if
  the test itself writes an object through a pointer of one type and reads it
  through another, the result is not reliable; `WP_MODEL=Typed` is strict.
- Memory allocated for anything but bytes is taken for bigger than it is: an
  access past its end is not found.
- What is known about a string is forgotten when any other characters are
  changed, because allocated blocks are not known to be different.
- Formats are checked by the compiler, not here.
- A test that never gives a verdict because it hangs, or stops in a failed
  `CHECK_RC()`, is not found. `CHECK_RC()` is taken for a problem of the
  environment and not for a verdict.

Frama-C 33.0 has contradictory axioms on strings, `run.sh` replaces them with
corrected ones, so use it and not `frama-c` directly.
