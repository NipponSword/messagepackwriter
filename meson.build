# SPDX-FileCopyrightText: 2025 DESY and the Constellation authors
# SPDX-License-Identifier: CC0-1.0

project('MessagePackWriter Satellite',
        ['cpp'],
        version: '0.1',
        license: 'EUPL-1.2',
        default_options: ['warning_level=3', 'cpp_std=c++20'],)

msgpack_cxx_dep = dependency('msgpack-cxx', version: '>=7.0.0', include_type: 'system', default_options: ['boost=disabled', 'tests=disabled'])

# Setting for Meson template
satellite_type = 'MessagePackWriter'
satellite_sources = files('MessagePackWriterSatellite.cpp')
satellite_dependencies = [msgpack_cxx_dep]
satellite_generator = files('generator.cpp')
satellite_main = files('main.cpp')

# Constellation subproject options
constellation_sp_opt = [
  'impl_py=disabled',
  'cxx_tests=disabled',
  'cxx_tools=false',
  'build_gui=none',
  'build_satellites=false',
]

# Configure main.cpp to load DSO from build directory
build_data = configuration_data()
build_data.set('builddir', meson.project_build_root())
satellite_main_conf = configure_file(
  input: satellite_main,
  output: 'main.cpp',
  configuration: build_data,
)

build_vcs_hpp = vcs_tag(input: 'build_vcs.hpp.in',
                        output: 'build_vcs.hpp',
                        fallback: '',
                        command: ['git', 'describe', '--tags', '--always', '--dirty'])

# Get Constellation dependencies
satellite_dep = dependency('ConstellationSatellite', default_options: constellation_sp_opt)
exec_dep = dependency('ConstellationExec', default_options: constellation_sp_opt)

# Installation directory for satellite
constellation_bindir = exec_dep.get_variable('bindir', default_value: get_option('prefix') / get_option('bindir'))
constellation_libdir = exec_dep.get_variable('libdir', default_value: get_option('prefix') / get_option('libdir'))
satellite_libdir = constellation_libdir / 'ConstellationSatellites'

# Create satellite library
shared_library(
  satellite_type,
  sources: [satellite_generator, build_vcs_hpp, satellite_sources],
  dependencies: [satellite_dep] + satellite_dependencies,
  gnu_symbol_visibility: 'hidden',
  install: true,
  install_dir: satellite_libdir,
  install_rpath: constellation_libdir,
)

# Create satellite executable
executable('Satellite' + satellite_type,
  sources: [satellite_main_conf, build_vcs_hpp],
  dependencies: [exec_dep],
  install: true,
  install_dir: constellation_bindir,
  install_rpath: constellation_libdir,
)
