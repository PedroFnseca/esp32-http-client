# Tests

## Requirements

`platformio` (and `gcovr`, `jq`, `column` for coverage)

## Run tests

```bash
pio test -v -e native-test
```

## Coverage

```bash
rm -rf .pio/build/native-test

export PLATFORMIO_BUILD_FLAGS="--coverage -lgcov"
pio test -v -e native-test

bash test/coverage.sh
```

## CI

`.github/workflows/unit-tests.yml` runs the same commands and, on `main`, updates the coverage badge in `README.md` and `docs/index.md`.