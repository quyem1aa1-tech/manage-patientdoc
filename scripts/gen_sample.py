#!/usr/bin/env python3
import random
from pathlib import Path

FIRST_NAMES = ["An", "Binh", "Cuong", "Dung", "Hoa", "Linh", "Minh", "Nam"]
CITIES = ["HoChiMinh", "HaNoi", "DaNang", "CanTho", "BinhDuong"]


def generate_sample(output_file: Path, num_records: int = 5) -> None:
    output_file.parent.mkdir(parents=True, exist_ok=True)

    with open(output_file, "w", encoding="utf-8") as f:
        f.write(f"{num_records}\n")
        for i in range(num_records):
            name = random.choice(FIRST_NAMES)
            age = random.randint(18, 24)
            student_id = f"2112{i + 1:04d}"
            city = random.choice(CITIES)
            f.write(f"{name} {age} {student_id} {city}\n")

    print(f"[+] Successfully generated {num_records} records at: {output_file}")


if __name__ == "__main__":

    repo_root = Path(__file__).resolve().parent.parent
    target_path = repo_root / "tests" / "data" / "sample.txt"

    generate_sample(target_path, num_records=5)
