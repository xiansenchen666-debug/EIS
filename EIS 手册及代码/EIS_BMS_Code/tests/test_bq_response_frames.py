"""Compile and exercise the actual BQ frame validator on Windows."""

import os
from pathlib import Path
import re
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "CubeCommon/L2_BSP/BSP_BQ7982X.c"
HEADER = ROOT / "CubeCommon/L2_BSP/BSP_BQ7982X.h"


def extract_function(source, name):
    start = re.search(r"^(?:int|uint16_t) " + name + r"\(", source, re.M).start()
    opening = source.index("{", start)
    depth = 1
    position = opening + 1
    while depth:
        depth += (source[position] == "{") - (source[position] == "}")
        position += 1
    return source[start:position]


HARNESS = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void seal(uint8_t *frame, int length) {
    uint16_t crc = CRC16(frame, length - 2);
    frame[length - 2] = (uint8_t)crc;
    frame[length - 1] = (uint8_t)(crc >> 8);
}

int main(void) {
    uint8_t frame[9] = {0x02, 0x00, 0x07, 0xD4, 0, 0, 0x10, 0xB5, 0x3C};
    uint8_t count[7] = {0, 0, 0, 3, 12, 0, 0};
    uint8_t stack[14] = {0, 1, 0, 3, 12, 0, 0, 0, 0x80, 0, 3, 12, 0, 0};

    assert(CRC16(frame, 7) == 0x3CB5);
    assert(BQ7982X_ValidateReadFrames(frame, 0, 0x07D4, 3, FRMWRT_SGL_R, 9) == 0);
    frame[1] = 0x80;
    seal(frame, 9);
    assert(BQ7982X_ValidateReadFrames(frame, 0, 0x07D4, 3, FRMWRT_SGL_R, 9) == 0);
    frame[1] = 1;
    seal(frame, 9);
    assert(BQ7982X_ValidateReadFrames(frame, 0, 0x07D4, 3, FRMWRT_SGL_R, 9) != 0);
    frame[1] = 0;
    seal(frame, 9);
    frame[4] ^= 1;
    assert(BQ7982X_ValidateReadFrames(frame, 0, 0x07D4, 3, FRMWRT_SGL_R, 9) != 0);
    seal(frame, 9);
    assert(BQ7982X_ValidateReadFrames(frame, 0, 0x07D5, 3, FRMWRT_SGL_R, 9) != 0);
    assert(BQ7982X_ValidateReadFrames(frame, 0, 0x07D4, 3, FRMWRT_SGL_R, 8) != 0);
    frame[0] = 1;
    seal(frame, 9);
    assert(BQ7982X_ValidateReadFrames(frame, 0, 0x07D4, 3, FRMWRT_SGL_R, 9) != 0);
    assert(BQ7982X_ValidateReadFrames(NULL, 0, 3, 1, FRMWRT_SGL_R, 7) != 0);
    assert(BQ7982X_ValidateReadFrames(count, 0, 3, 0, FRMWRT_SGL_R, 7) != 0);
    assert(BQ7982X_ValidateReadFrames(count, 0, 3, 129, FRMWRT_SGL_R, 7) != 0);
    assert(BQ7982X_ValidateReadFrames(count, 0, 3, 1, 0xFF, 7) != 0);
    seal(count, 7);
    assert(BQ7982X_ValidateReadFrames(count, 0, 3, 1, FRMWRT_SGL_R, 7) == 0);
    count[1] = 0x80;
    seal(count, 7);
    assert(BQ7982X_ValidateReadFrames(count, 0, 3, 1, FRMWRT_SGL_R, 7) == 0);
    if (TOTALBOARDS == 1) {
        assert(BQ7982X_ValidateReadFrames(count, 1, 3, 1, FRMWRT_SGL_R, 7) != 0);
        assert(BQ7982X_ValidateReadFrames(count, 0, 3, 1, FRMWRT_ALL_R, 7) == 0);
    } else {
        seal(stack, 7);
        seal(stack + 7, 7);
        assert(BQ7982X_ValidateReadFrames(stack, 0, 3, 1, FRMWRT_ALL_R, 14) == 0);
        stack[8] = 1;
        seal(stack + 7, 7);
        assert(BQ7982X_ValidateReadFrames(stack, 0, 3, 1, FRMWRT_ALL_R, 14) != 0);
    }
    puts("PASS: captured frame, both status bits, cell count, CRC, address, length, and device order");
    return 0;
}
"""


class ResponseFrameTests(unittest.TestCase):
    def test_actual_c_validator(self):
        installer = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
        installation = subprocess.check_output(
            [str(installer), "-latest", "-products", "*", "-requires",
             "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
            text=True,
        ).strip()
        self.assertTrue(installation, "MSVC Build Tools are required")
        msvc = sorted((Path(installation) / "VC/Tools/MSVC").iterdir())[-1]
        kits = Path(os.environ["ProgramFiles(x86)"]) / "Windows Kits/10"
        sdk = sorted(path for path in (kits / "Include").iterdir()
                     if (kits / "Lib" / path.name / "ucrt/x64").exists())[-1]
        compiler = msvc / "bin/Hostx64/x64/cl.exe"
        env = dict(os.environ)
        env["PATH"] = str(compiler.parent) + os.pathsep + env["PATH"]
        source = SOURCE.read_text(encoding="utf-8-sig")
        table = re.search(r"(?:static\s+)?(?:const\s+)?uint16_t\s+crc16_table\s*\[[^]]*\]\s*=\s*\{.*?\};",
                          source, re.S).group()
        header = HEADER.read_text(encoding="utf-8-sig")
        macros = "\n".join(re.findall(r"^#define FRMWRT_(?:SGL_R|ALL_R)\b[^\r\n]*", header, re.M))
        body = ("#include <stdint.h>\n#include <stddef.h>\n" + macros + "\n" + table + "\n" +
                extract_function(source, "CRC16") + "\n" +
                extract_function(source, "BQ7982X_ValidateReadFrames") + HARNESS)
        with tempfile.TemporaryDirectory(prefix="bq_frames_") as folder:
            folder = Path(folder)
            test_source = folder / "frames.c"
            test_source.write_text(body, encoding="utf-8")
            for boards in (1, 2):
                with self.subTest(boards=boards):
                    executable = folder / "frames.exe"
                    command = [str(compiler), "/nologo", "/utf-8", "/W4", "/WX",
                               f"/DTOTALBOARDS={boards}", f"/I{msvc / 'include'}",
                               f"/I{sdk / 'ucrt'}", str(test_source),
                               f"/Fo{folder / 'frames.obj'}", f"/Fe{executable}", "/link",
                               f"/LIBPATH:{msvc / 'lib/x64'}",
                               f"/LIBPATH:{kits / 'Lib' / sdk.name / 'ucrt/x64'}",
                               f"/LIBPATH:{kits / 'Lib' / sdk.name / 'um/x64'}"]
                    compiled = subprocess.run(command, env=env, capture_output=True, text=True)
                    self.assertEqual(compiled.returncode, 0, compiled.stdout + compiled.stderr)
                    tested = subprocess.run([str(executable)], capture_output=True, text=True)
                    self.assertEqual(tested.returncode, 0, tested.stdout + tested.stderr)
                    print(tested.stdout.strip())


if __name__ == "__main__":
    unittest.main()
