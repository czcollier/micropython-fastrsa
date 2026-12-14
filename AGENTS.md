# AGENTS.md

`micropython-fastrsa` is a standalone external MicroPython user C module (`fastrsa`) that wraps MicroPython's bundled **mbedTLS 3.x** library to expose native RSA-SHA256 (RSASSA-PKCS1-v1_5) signing.

This repository contains **no** MicroPython source tree, CI workflow, or test harness; it compiles only when passed to a MicroPython port build via `USER_C_MODULES`.

## Repository Layout

- `modules/fastrsa/fastrsa.c` — C implementation (`fastrsa_sign`) and MicroPython module registration (`fastrsa.sign`).
- `modules/fastrsa/micropython.cmake` — CMake integration (`usermod_fastrsa` `INTERFACE` library linked into `usermod`) for CMake ports (`rp2`, `esp32`, etc.).
- `modules/fastrsa/micropython.mk` — Make integration (`SRC_USERMOD`) for Make ports (`unix`, `stm32`, etc.).
- `README.md` — Human-facing documentation.

Keep source and build files under `modules/fastrsa/` (not at the repository root), because Make builds discover `$(USER_C_MODULES)/*/micropython.mk`.

## Build & Verification

Compiling and running tests requires an external local `micropython` checkout.

### Fastest Local Build & Verification (Unix Port)

```bash
make -C /path/to/micropython/ports/unix USER_C_MODULES=/path/to/micropython-fastrsa/modules
```

Run the built binary (e.g., `ports/unix/build-standard/micropython`) to test `import fastrsa` and `fastrsa.sign(message, n, e, d, p, q)`:

- Verify the returned PKCS#1 v1.5 SHA-256 signature against a real RSA keypair (for example, using host Python `cryptography` or `openssl`).
- Exercise error paths: wrong argument count, non-buffer arguments (`TypeError`), and invalid key components (`ValueError`).

### CMake Embedded Build Check (e.g., RP2 / Pico W)

```bash
make -C /path/to/micropython/ports/rp2 BOARD=RPI_PICO_W \
  USER_C_MODULES=/path/to/micropython-fastrsa/modules/fastrsa/micropython.cmake
```

Non-TLS board targets (such as base `RPI_PICO`) do not enable mbedTLS by default.

### Build Gotchas & Reporting

- **Stale QSTR / dependency tracking:** Run `make clean` in the target MicroPython port if you add or rename files or QSTRs and incremental builds miss them.
- **Honest verification reporting:** If no local MicroPython checkout or cross-compiler toolchain is available, state explicitly that compilation and runtime tests were not run — never imply a build succeeded without running it.

## Architecture & Compatibility Invariants

- **Build-system parity:** Any file added, renamed, or removed under `modules/fastrsa/` must be updated in **both** `modules/fastrsa/micropython.cmake` and `modules/fastrsa/micropython.mk`. Never hardcode absolute paths — use `${CMAKE_CURRENT_LIST_DIR}` (CMake) and `$(USERMOD_DIR)` (Make).
- **Use bundled mbedTLS only:** Do not vendor third-party RSA/crypto C code; the repository intentionally relies on MicroPython's bundled mbedTLS.
- **mbedTLS 3.x API:** `modules/fastrsa/fastrsa.c` targets mbedTLS 3.x (`mbedtls_rsa_init(&rsa)` and 7-argument `mbedtls_rsa_rsassa_pkcs1_v15_sign`). Do not mix 2.x/3.x signatures without explicit `#if MBEDTLS_VERSION_MAJOR` guards.
- **MicroPython C API style:**
  - Uses 2-argument `MP_REGISTER_MODULE(MP_QSTR_fastrsa, fastrsa_user_cmodule);` (no `MODULE_FASTRSA_ENABLED` preprocessor guard needed).
  - Keep `#ifndef STATIC / #define STATIC static / #endif` (or `static` if targeting MicroPython >= 1.23 exclusively) and wrap exception strings with `MP_ERROR_TEXT(...)`.
  - Keep module globals tables `const` / ROM-backed (`MP_ROM_QSTR`, `MP_ROM_PTR`).
- **Public API & parameter-order trap:**
  - Python signature is positional-only: `fastrsa.sign(message, n, e, d, p, q) -> bytes` (`message` is raw unhashed bytes; key components are unsigned big-endian bytes).
  - **Watch the order difference:** Python takes `(n, e, d, p, q)`, whereas `mbedtls_rsa_import_raw` takes `(n, p, q, d, e)`. Do not break the Python argument order or silently mix the two.

## C, MicroPython & Security Rules

- **Validate Python arguments before initializing mbedTLS state:** `mp_get_buffer_raise` raises via `nlr_raise` (`longjmp`), bypassing any cleanup code below it. Extract all `mp_buffer_info_t` inputs before calling `mbedtls_*_init` / `mbedtls_ctr_drbg_seed`. *(Note: existing `fastrsa.c` currently calls `mp_get_buffer_raise` for key arguments after seeding `ctr_drbg` and omits `ctr_drbg`/`entropy` free on some error paths — fix this with a unified cleanup path whenever refactoring `fastrsa_sign`.)*
- **Always free before raising:** Never call `mp_raise_*` while mbedTLS contexts (`rsa`, `ctr_drbg`, `entropy`) are still live. Store the error message, jump to a single cleanup label (`goto cleanup`), free all initialized contexts, and then raise.
- **Check every mbedTLS return value:** Check `mbedtls_ctr_drbg_seed`, `mbedtls_rsa_import_raw`, `mbedtls_rsa_complete`, `mbedtls_md_info_from_type` (for `NULL`), `mbedtls_md`, and `mbedtls_rsa_rsassa_pkcs1_v15_sign`.
- **Stack budget awareness:** Microcontrollers have small C stacks, and `fastrsa_sign` already places `signature_buf[MBEDTLS_MPI_MAX_SIZE]` (typically 1024 bytes) on the stack. Avoid adding large stack buffers and verify `key_len <= sizeof(signature_buf)`.
- **Secret hygiene:** Never print or log private key material (`d`, `p`, `q`) or include key bytes in exception messages; zeroize any temporary sensitive buffers with `mbedtls_platform_zeroize`.

## Documentation & Repo Hygiene

- Update `README.md` whenever changing public functions, parameter order/types, error messages, MicroPython/mbedTLS version requirements, or build paths.
- Use LF (Unix) line endings across all files.
- Never commit build artifacts (`*.o`, `*.d`, `*.elf`, `*.uf2`, `build*/`) or a nested `micropython/` checkout.
- Do not add or claim a software license unless a `LICENSE` file is explicitly provided by the maintainer.
