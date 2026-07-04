# Examples

Build with `-DBKPLIFT_BUILD_EXAMPLES=ON` (default). Binaries are placed in `build/examples/`.

| Program | Description |
|---------|-------------|
| `example_basic` | Lift a hand-crafted seed cover (`bkplift_lift`, DL_R) |
| `example_separate` | Separate a cut from an LP point (`bkplift_separate`) |
| `example_c_api` | Same lifting task via the C wrapper `bkplift_lift_cover` |

```bash
cd build
./examples/example_basic
./examples/example_separate
./examples/example_c_api
```

Source files are self-contained and may be copied as templates for your project.
