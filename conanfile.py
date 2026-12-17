"""Conanfile module for this project."""
from conan import ConanFile
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain


class ProjectConan(ConanFile):
    """This class defines the handling for different setups."""

    settings = 'os', 'compiler', 'build_type', 'arch'
    options = {
        'with_tests': [True, False],
        'with_benchmarks': [True, False],
    }
    default_options = {'with_tests': True, 'with_benchmarks': True}

    def requirements(self):
        """Override the requirements method and define packages depending on the arch type."""
        if self.options.with_tests:
            self.requires('catch2/3.16.1')
        if self.options.with_benchmarks:
            self.requires('benchmark/1.9.5')

    def generate(self):
        """Generate CMake dependency and toolchain files."""
        CMakeDeps(self).generate()
        toolchain = CMakeToolchain(self)
        toolchain.user_presets_path = None
        toolchain.cache_variables['ENABLE_TESTING'] = bool(self.options.with_tests)
        toolchain.cache_variables['ENABLE_BENCHMARKS'] = bool(self.options.with_benchmarks)
        toolchain.cache_variables['THERMOCOUPLE_USE_CONAN_PROVIDER'] = False
        toolchain.generate()

    def build(self):
        """Override the build method."""
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
