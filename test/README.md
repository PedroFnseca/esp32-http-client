# Tests

## Requirements

`platformio` and `gcovr`

## Run tests

```bash
pio test -v -e native-test
```

## Coverage

```bash
rm -rf .pio/build/native-test
PLATFORMIO_BUILD_FLAGS="--coverage -lgcov" pio test -e native-test

gcovr --root . --filter 'src/' --object-directory .pio/build/native-test \
      --sort filename --txt --print-summary
```

HTML report: add `--html-details coverage.html`.

## CI

`.github/workflows/unit-tests.yml` runs the same commands and, on `main`, updates the coverage badge in `README.md` and `docs/index.md`.