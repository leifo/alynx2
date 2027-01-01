# Test dependencies

These unmodified, MIT-licensed sources are used only by the test binaries.
The license files are in the corresponding directories.

* [Unity 2.7.0](https://github.com/ThrowTheSwitch/Unity/tree/b6763fbd9cedfacaa89e2ad9fd00d615a234e355)
  includes the core files from `src`, plus `extras/fixture/src` and
  `extras/memory/src`. The C sources and headers are flattened into `unity/`.
* [fff](https://github.com/meekrosoft/fff/tree/5111c61e1ef7848e3afd3550044a8cf4405f4199)
  supplies `fff.h` and `LICENSE` from the repository root.

To upgrade, replace the files from a pinned upstream revision, keep the license
notices, update these links and run the complete target matrix. Check both the
exit status and a deliberate failure when changing Unity's output format.
