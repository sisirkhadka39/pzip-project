# Use this to generate a large file for the demo
import sys

def generate_file(filename, size_mb):
    print(f"Generating {size_mb}MB file: {filename}...")
    chunk = "a" * 50 + "b" * 50 + "c" * 20 + "\n"
    # Create enough chunks to fill the size
    # 1 MB = 1024 * 1024 bytes
    bytes_needed = size_mb * 1024 * 1024
    repetitions = bytes_needed // len(chunk)
    
    with open(filename, "w") as f:
        for _ in range(repetitions):
            f.write(chunk)
    
    print("Done.")

if __name__ == "__main__":
    generate_file("test_file.txt", 200) # Generates a 200MB file
