"""Verify object pooling with small synthetic C++ test targets."""
import json
from pathlib import Path
import subprocess
import tempfile
import unittest

HELPER = Path(__file__).resolve().parents[2] / "cmake/ShareHostTestObjects.cmake"


class ObjectSharingTests(unittest.TestCase):
    def test_compile_contexts_and_executable_results(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "shared.cpp").write_text(
                "#ifndef VALUE\n#error missing compile definition\n#endif\n"
                "int value() { return VALUE; }\n"
            )
            (root / "test.cpp").write_text(
                "int value();\nint main() { return value() == VALUE ? 0 : 1; }\n"
            )
            (root / "CMakeLists.txt").write_text(f"""
cmake_minimum_required(VERSION 3.16)
project(sharing_test LANGUAGES CXX)
enable_testing()
add_library(ZLIB::ZLIB INTERFACE IMPORTED)
foreach(name IN ITEMS a_tests b_tests c_tests d_tests e_tests)
    add_executable(${{name}} test.cpp shared.cpp)
    target_link_libraries(${{name}} PRIVATE ZLIB::ZLIB)
    target_compile_features(${{name}} PRIVATE cxx_std_17)
    target_compile_options(${{name}} PRIVATE -Wall -Wextra -Werror)
    add_test(NAME ${{name}} COMMAND ${{name}})
endforeach()
target_compile_definitions(a_tests PRIVATE VALUE=1)
target_compile_definitions(b_tests PRIVATE VALUE=1)
target_compile_definitions(c_tests PRIVATE VALUE=2)
target_compile_definitions(d_tests PRIVATE VALUE=2)
target_compile_definitions(e_tests PRIVATE VALUE=1)
target_compile_options(e_tests PRIVATE -Wno-unused-function)
include("{HELPER.as_posix()}")
fq_share_host_test_objects(shared.cpp)
""")
            build = root / "build"
            subprocess.run(["cmake", "-S", str(root), "-B", str(build),
                            "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON"], check=True)
            commands = json.loads((build / "compile_commands.json").read_text())
            shared = [c for c in commands if Path(c["file"]).name == "shared.cpp"]
            tests = [c for c in commands if Path(c["file"]).name == "test.cpp"]
            self.assertEqual(len(shared), 3, shared)
            self.assertEqual(len(tests), 5, tests)
            subprocess.run(["cmake", "--build", str(build), "--parallel", "2"], check=True)
            subprocess.run(["ctest", "--test-dir", str(build), "--output-on-failure"], check=True)


if __name__ == "__main__":
    unittest.main()
