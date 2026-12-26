#!/usr/bin/env python3
"""Convert local TFT image resources into unpacked 8bpp grayscale C image data."""

from __future__ import annotations

import argparse
from collections import deque
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable

from PIL import Image, ImageOps


SUPPORTED_SUFFIXES = {".bmp", ".png", ".jpg", ".jpeg"}


@dataclass
class ImageResource:
    path: Path
    symbol_suffix: str
    width: int
    height: int
    data: bytes


def iter_image_files(folder: Path) -> Iterable[Path]:
    for path in sorted(folder.iterdir(), key=lambda item: item.name.lower()):
        if path.is_file() and path.suffix.lower() in SUPPORTED_SUFFIXES:
            yield path


def make_identifier(stem: str) -> str:
    parts: list[str] = []
    needs_separator = False

    for char in stem:
        if char.isascii() and char.isalnum():
            parts.append(char.upper())
            needs_separator = False
        elif char.isascii() and char == "_":
            if parts and parts[-1] != "_":
                parts.append("_")
            needs_separator = False
        else:
            if needs_separator and parts and parts[-1] != "_":
                parts.append("_")
            parts.append(f"U{ord(char):04X}")
            needs_separator = True

    identifier = "".join(parts).strip("_")
    if not identifier:
        identifier = "IMG"
    if identifier[0].isdigit():
        identifier = f"IMG_{identifier}"

    return identifier


def prepare_image(path: Path) -> Image.Image:
    image = ImageOps.exif_transpose(Image.open(path)).convert("RGBA")
    return image.transpose(Image.Transpose.ROTATE_270)


def color_is_near(pixel: tuple[int, int, int], reference: tuple[int, int, int], threshold: int) -> bool:
    return max(abs(pixel[index] - reference[index]) for index in range(3)) <= threshold


def build_background_mask(image: Image.Image, threshold: int) -> list[bool]:
    rgba = image.convert("RGBA")
    width, height = rgba.size
    alpha_values = [alpha for _red, _green, _blue, alpha in rgba.getdata()]

    if any(alpha == 0 for alpha in alpha_values):
        return [alpha == 0 for alpha in alpha_values]

    rgb = rgba.convert("RGB")
    pixels = rgb.load()
    reference = pixels[0, 0]
    mask = [False] * (width * height)
    visited = [False] * (width * height)
    queue: deque[tuple[int, int]] = deque()

    for x in range(width):
        queue.append((x, 0))
        queue.append((x, height - 1))
    for y in range(height):
        queue.append((0, y))
        queue.append((width - 1, y))

    while queue:
        x, y = queue.popleft()
        offset = y * width + x
        if visited[offset]:
            continue
        visited[offset] = True

        if not color_is_near(pixels[x, y], reference, threshold):
            continue

        mask[offset] = True
        if x > 0:
            queue.append((x - 1, y))
        if x + 1 < width:
            queue.append((x + 1, y))
        if y > 0:
            queue.append((x, y - 1))
        if y + 1 < height:
            queue.append((x, y + 1))

    return mask


def rgb_to_brightness_index(red: int, green: int, blue: int) -> int:
    gray = round((0.299 * red) + (0.587 * green) + (0.114 * blue))
    index = 1 + round(((255 - gray) * 254) / 255)
    if index < 1:
        return 1
    if index > 255:
        return 255
    return int(index)


def convert_image(path: Path, background_threshold: int) -> ImageResource:
    image = prepare_image(path)
    background_mask = build_background_mask(image, background_threshold)
    output_image = Image.new("RGBA", image.size, (0, 0, 0, 255))
    output_image.alpha_composite(image)
    indices = bytearray()

    for offset, (red, green, blue) in enumerate(output_image.convert("RGB").getdata()):
        if background_mask[offset]:
            indices.append(0)
        else:
            indices.append(rgb_to_brightness_index(red, green, blue))

    return ImageResource(
        path=path,
        symbol_suffix=make_identifier(path.stem),
        width=image.width,
        height=image.height,
        data=bytes(indices),
    )


def format_byte_array(data: bytes, indent: str = "    ", columns: int = 12) -> str:
    lines: list[str] = []
    for offset in range(0, len(data), columns):
        chunk = data[offset : offset + columns]
        lines.append(indent + ", ".join(f"0x{value:02X}u" for value in chunk) + ",")
    return "\n".join(lines)


def write_c_file(resources: list[ImageResource], output_c: Path) -> None:
    lines: list[str] = [
        "/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************",
        " *                                                DE.POWER Co., Ltd                                                 *",
        " *                                              Product R & D department                                            *",
        " *                                                Software Department                                               *",
        " *                                                All Rights Reserved.                                              */",
        "/********************************************************************************************************************",
        " * @file            SSP_TFT_DRAW_IMAGE_8BIT.c",
        " * @brief           TFT 8bit image resource module.",
        " * @details         Auto-generated by TFT 8bit image resource conversion script. Index 0 is background.",
        " * @author          Codex",
        " * @version         V1.00",
        " * @date            2026-05-21",
        " * @copyright       DE.POWER",
        " * *****************************************************************************************************************/",
        "",
        '#include "ProjectConfig.h"',
        '#include "SSP_TFT_DRAW_IMAGE_8BIT.h"',
        "",
        "#ifdef SSP_USED_MODULE_TFT_DRAW",
        "",
    ]

    for resource in resources:
        data_name = f"gsSSPTFTDrawImage8BppData_{resource.symbol_suffix}"
        image_name = f"gSSPTFTDrawImage8Bpp_{resource.symbol_suffix}"
        lines.extend(
            [
                f"static const uint8_t {data_name}[] =",
                "{",
                format_byte_array(resource.data),
                "};",
                "",
                f"const tSSPTFTDrawImage8Bpp_t {image_name} =",
                "{",
                f"    .Width = {resource.width}u,",
                f"    .Height = {resource.height}u,",
                f"    .Data = {data_name},",
                f"    .DataSize = sizeof({data_name}),",
                "};",
                "",
            ]
        )

    lines.extend(
        [
            "const tSSPTFTDrawImage8Bpp_t* const gSSPTFTDrawImage8BppList[] =",
            "{",
        ]
    )
    for resource in resources:
        lines.append(f"    &gSSPTFTDrawImage8Bpp_{resource.symbol_suffix},")
    lines.extend(
        [
            "};",
            "",
            f"const uint8_t gSSPTFTDrawImage8BppCount = {len(resources)}u;",
            "const uint32_t gSSPTFTDrawImage8BppFlashSize =",
            "    (uint32_t)(sizeof(gSSPTFTDrawImage8BppList) + sizeof(gSSPTFTDrawImage8BppCount) + sizeof(gSSPTFTDrawImage8BppFlashSize)",
        ]
    )
    for resource in resources:
        lines.append(
            f"               + sizeof(gSSPTFTDrawImage8Bpp_{resource.symbol_suffix})"
            f" + sizeof(gsSSPTFTDrawImage8BppData_{resource.symbol_suffix})"
        )
    lines.extend(
        [
            "              );",
            "",
            "#endif",
            "",
        ]
    )

    output_c.write_text("\n".join(lines), encoding="utf-8")


def write_h_file(resources: list[ImageResource], output_h: Path) -> None:
    lines: list[str] = [
        "/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************",
        " *                                                DE.POWER Co., Ltd                                                 *",
        " *                                              Product R & D department                                            *",
        " *                                                Software Department                                               *",
        " *                                                All Rights Reserved.                                              */",
        "/********************************************************************************************************************",
        " * @file            SSP_TFT_DRAW_IMAGE_8BIT.h",
        " * @brief           TFT 8bit image resource module API.",
        " * @details         Auto-generated 8bit image resource declarations.",
        " * @author          Codex",
        " * @version         V1.00",
        " * @date            2026-05-21",
        " * @copyright       DE.POWER",
        " * *****************************************************************************************************************/",
        "#ifndef __SSP_TFT_DRAW_IMAGE_8BIT_H__",
        "#define __SSP_TFT_DRAW_IMAGE_8BIT_H__",
        "",
        '#include "SSP_TFT_DRAW.h"',
        "",
        "#ifdef SSP_USED_MODULE_TFT_DRAW",
        "#define SSP_TFT_DRAW_IMAGE_8BIT_RESOURCE_GENERATED (1u)",
        "",
    ]

    for resource in resources:
        lines.append(f"extern const tSSPTFTDrawImage8Bpp_t gSSPTFTDrawImage8Bpp_{resource.symbol_suffix};")

    lines.extend(
        [
            "extern const tSSPTFTDrawImage8Bpp_t* const gSSPTFTDrawImage8BppList[];",
            "extern const uint8_t gSSPTFTDrawImage8BppCount;",
            "extern const uint32_t gSSPTFTDrawImage8BppFlashSize;",
            "",
            "#endif",
            "",
            "#endif",
            "",
        ]
    )

    output_h.write_text("\n".join(lines), encoding="utf-8")


def estimate_flash(resources: list[ImageResource]) -> tuple[int, int, int]:
    data_bytes = sum(len(resource.data) for resource in resources)
    descriptor_bytes = len(resources) * 12
    list_bytes = len(resources) * 4
    total_bytes = data_bytes + descriptor_bytes + list_bytes + 5
    return data_bytes, descriptor_bytes + list_bytes + 5, total_bytes


def parse_args() -> argparse.Namespace:
    script_dir = Path(__file__).resolve().parent
    default_output_c = script_dir / "SSP_TFT_DRAW_IMAGE_8BIT.c"
    default_output_h = script_dir / "SSP_TFT_DRAW_IMAGE_8BIT.h"

    parser = argparse.ArgumentParser(description="Convert local images into 8bpp brightness-indexed TFT C resources.")
    parser.add_argument("--output-c", type=Path, default=default_output_c, help="Generated C file path.")
    parser.add_argument("--output-h", type=Path, default=default_output_h, help="Generated H file path.")
    parser.add_argument("--background-threshold", type=int, default=24, help="Border-connected background color threshold.")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    image_folder = Path(__file__).resolve().parent
    resources = [
        convert_image(path, args.background_threshold)
        for path in iter_image_files(image_folder)
    ]

    if not resources:
        print("No image files found.")
        return 1

    args.output_c.parent.mkdir(parents=True, exist_ok=True)
    args.output_h.parent.mkdir(parents=True, exist_ok=True)
    write_c_file(resources, args.output_c)
    write_h_file(resources, args.output_h)

    data_bytes, overhead_bytes, total_bytes = estimate_flash(resources)
    print(f"Generated {args.output_c}")
    print(f"Generated {args.output_h}")
    for resource in resources:
        print(f"{resource.path.name}: {resource.width}x{resource.height}, data {len(resource.data)} bytes")
    print(
        "Flash estimate: "
        f"{total_bytes} bytes total "
        f"(data {data_bytes}, descriptors/lists {overhead_bytes})."
    )

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
