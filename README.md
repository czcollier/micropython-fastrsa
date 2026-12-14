# micropython-fastrsa

A native C user module for [MicroPython](https://github.com/micropython/micropython) that wraps MicroPython's bundled mbedTLS library to perform fast RSA-SHA256 (RSASSA-PKCS1-v1_5) signing.

Pure-Python RSA signing on microcontrollers such as the Raspberry Pi Pico W is slow due to software big-integer arithmetic. Calling mbedTLS directly from C makes operations like RS256 JWT signing fast without adding an external cryptography library.

## Features

- Native C signing backed by MicroPython's built-in **mbedTLS** (no extra third-party dependencies).
- Computes **SHA-256 + RSASSA-PKCS1-v1_5** in a single call (compatible with JWT `RS256`).
- Uses RSA CRT parameters (`p`, `q`) and mbedTLS `CTR-DRBG` blinding for fast, randomized signing.
- Includes build definitions for both **CMake** (`rp2`, `esp32`, etc.) and **Make** (`unix`, `stm32`, etc.) ports.

## Requirements

- MicroPython built from source (versions using the 2-argument `MP_REGISTER_MODULE` macro and **mbedTLS 3.x**).
- A port or board build with mbedTLS enabled (RSA, SHA-256, entropy, and CTR-DRBG), such as `RPI_PICO_W`, `RPI_PICO2_W`, `ESP32_GENERIC`, or the `unix` port. Non-TLS targets such as the base `RPI_PICO` do not link mbedTLS by default.

## Building

Clone this repository alongside your MicroPython source tree:

```bash
git clone https://github.com/czcollier/micropython-fastrsa.git
```

### CMake Ports (`rp2`, `esp32`, ...)

Pass the path to `modules/fastrsa/micropython.cmake` via `USER_C_MODULES`:

```bash
# Example: Raspberry Pi Pico W
cd /path/to/micropython/ports/rp2
make BOARD=RPI_PICO_W USER_C_MODULES=/path/to/micropython-fastrsa/modules/fastrsa/micropython.cmake
```

For `esp32`, source your ESP-IDF environment first and build from `ports/esp32` (for example, `make BOARD=ESP32_GENERIC USER_C_MODULES=/path/to/micropython-fastrsa/modules/fastrsa/micropython.cmake`).

### Make Ports (`unix`, `stm32`, ...)

Pass the parent `modules` directory containing `fastrsa/micropython.mk`:

```bash
# Example: Unix port
cd /path/to/micropython/ports/unix
make USER_C_MODULES=/path/to/micropython-fastrsa/modules
```

Once built, flash the firmware image to your device (for example, the generated `.uf2` on RP2) and `import fastrsa` in MicroPython.

## Usage

Pass the raw (unhashed) message bytes and the RSA key components as unsigned big-endian `bytes`:

```python
import fastrsa

message = b"header.payload"

# Unsigned big-endian bytes for your RSA private key components
n = b"..."  # modulus
e = b"\x01\x00\x01"  # public exponent (65537)
d = b"..."  # private exponent
p = b"..."  # first prime
q = b"..."  # second prime

signature = fastrsa.sign(message, n, e, d, p, q)
```

### Extracting Key Parameters from PEM

On a host machine, you can extract `(n, e, d, p, q)` from a standard PEM private key using [`cryptography`](https://cryptography.io/):

```python
from cryptography.hazmat.primitives.serialization import load_pem_private_key

def to_bytes(v: int) -> bytes:
    return v.to_bytes((v.bit_length() + 7) // 8, "big")

with open("private_key.pem", "rb") as f:
    key = load_pem_private_key(f.read(), password=None)

priv = key.private_numbers()
pub = priv.public_numbers
params = tuple(to_bytes(v) for v in (pub.n, pub.e, priv.d, priv.p, priv.q))
```

## API Reference

```python
fastrsa.sign(message, n, e, d, p, q) -> bytes
```

All six arguments are positional-only and accept any buffer-protocol object (`bytes`, `bytearray`, `memoryview`).

| Parameter | Description |
| --- | --- |
| `message` | Raw message bytes to sign (hashed internally with SHA-256 — do not pre-hash). |
| `n` | RSA modulus (unsigned big-endian bytes). |
| `e` | Public exponent (unsigned big-endian bytes, e.g. `b"\x01\x00\x01"` for `65537`). |
| `d` | Private exponent (unsigned big-endian bytes). |
| `p` | First prime factor (unsigned big-endian bytes). |
| `q` | Second prime factor (unsigned big-endian bytes). |

- **Returns:** `bytes` of length equal to the RSA modulus size in bytes (for example, `256` bytes for a 2048-bit key).
- **Raises:**
  - `TypeError` — wrong number of arguments or an argument does not support the buffer protocol.
  - `ValueError` — mbedTLS failure (`"mbedtls: Failed to seed RNG"`, `"mbedtls: Failed to complete key"`, or `"mbedtls: Signing failed"`).

## Repository Structure

```text
micropython-fastrsa/
├── README.md
└── modules/
    └── fastrsa/
        ├── fastrsa.c          # C module implementation and MicroPython bindings
        ├── micropython.cmake  # CMake build integration (rp2, esp32, ...)
        └── micropython.mk     # Make build integration (unix, stm32, ...)
```

## Limitations

- **Signing only:** Supports RSASSA-PKCS1-v1_5 with SHA-256 only (no verification, encryption, PSS padding, or alternate hash algorithms).
- **Raw key components only:** Does not parse PEM or DER keys on-device.
- **mbedTLS 3.x:** Targets mbedTLS 3.x APIs (`mbedtls_rsa_init(&rsa)` and 7-argument `mbedtls_rsa_rsassa_pkcs1_v15_sign`); older MicroPython builds using mbedTLS 2.x are incompatible without code changes.
- **Stack usage:** Allocates an `MBEDTLS_MPI_MAX_SIZE` buffer (typically 1024 bytes) on the C stack during `sign()`.

## Contributing

Bug reports, board compatibility notes, and pull requests are welcome. Please open an issue or submit a PR against `main`.
