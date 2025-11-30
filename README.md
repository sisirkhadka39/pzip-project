Parallel Zip (pzip) - CS380 Project

Authors: Sisir Khadka, Van Thuan Tran

Course: CS380 Operating Systems

Project Overview

This project is a high-performance, multi-threaded implementation of a Run-Length Encoding (RLE) compression tool. It utilizes the Linux Pthreads library and Memory Mapping (mmap) to maximize CPU utilization on multi-core systems.

Prerequisites

Linux Environment (Native or WSL2)

GCC Compiler

Make

Compilation

To build the project, run:

make


This will generate the pzip executable with -O3 optimizations and pthread linking.

Usage

To compress a file:

./pzip <input_file> > <output_file>


Demo / Testing

Generate a large test file (200MB) using the included Python script:

python3 test_gen.py


Run the compression and measure time:

time ./pzip test_file.txt > compressed.z


Verify the output size:

ls -lh


Key Features

Parallel Execution: Uses get_nprocs() to scale threads to hardware.

Memory Efficient: Uses mmap to avoid redundant memory copying.

Output Synchronization: Ensures sequential output order despite parallel execution.
