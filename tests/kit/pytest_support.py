"""Common pytest hooks. Bind them once in the project's conftest.py."""
import pytest

from . import targets


def bind(suite, prepare=None):
    """suite(config) lists sources. prepare(work, config) can stage generated code."""
    def pytest_generate_tests(metafunc):
        if "unity_case" in metafunc.fixturenames:
            metafunc.parametrize("amiga_target", targets(metafunc.config), scope="session")
            metafunc.parametrize("unity_case", suite(metafunc.config).cases())

    @pytest.fixture(scope="session")
    def unity_binary(request, tmp_path_factory, amiga_target):
        work = tmp_path_factory.mktemp("unity-" + amiga_target)
        config = request.config
        if prepare:
            prepare(work, config)
        return suite(config).build(amiga_target, work, config.getoption("amiga_out"))

    return pytest_generate_tests, unity_binary
