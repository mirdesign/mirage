# MirAge, a novel Matrix Analyzer for fast DNA classification

    www.mirdesign.nl/mirage

A research project for high performance pattern recognition and analysis on large data sets.

>High performance pattern recognition and analysis on large data sets: we present a new algorithm for rapidly assigning reads to reference sequences in large common used or custom DNA datasets. This novel standalone identification algorithm pursues an approach without domain specific interpretation of the data and utilizing a dot matrix comparison to calculate scores. Its implementation in the “MirAge” tool proved to be a fast and accurate solution when compared to existing methods for metagenomics read binning, representing the primary defined pillars usability, fast operation and fresh approach.

>This is part of a Manuscript.
>First public release: December 2025  
>Please refer to the Manuscript for further information.  
>url: https://www.biorxiv.org/content/10.64898/2025.12.02.691787v1  
>manual: www.mirdesign.nl/mirage


Compile 

    sh compile.sh

>Windows: `compile.bat`.

Test

    sh test/validate.sh

>Runs mirage.out on the sample data and compares the output byte-for-byte with the reference in `test/expected`.  
>Run this after every code change: the output must stay identical.

About 
>Version: 0.20  
>Created by: Maarten Pater (January 2015-2025)  
>Contact: mirage@mirdesign.nl | www.mirdesign.nl  
>License: Licensed under Creative Commons Attribution–NonCommercial 4.0 International (CC BY-NC 4.0) — free to use, share, and adapt, but not for commercial use.  
>Funded: European Commission, https://ror.org/00k4n6c32, 602525, 643476  

Changes in 0.20
- OpenCL synced with the CUDA code
- Small improvements
- Code reorganized in folders, unused code moved to `archive`.



This code is Beta. Although thoroughly tested and highly optimized for performance,
the code layout is not optimal. It is intended, since refactoring did interfere with 
performance and therefore did not got prioritized. 

Be aware:
- This code is provided "as is" without any guarantees or liability on any side.
- I'm sorry for the code layout. Performance and research were the priority.
- Debug information is really rudimentary.
- Some code placements are intentional to guarantee optimal performance.
- GPU and CPU code is mixed in the same files to guarantee optimal data transfer.
- Some comments are kept, to show an alternative approach (mostly for performance reasons). This is not really documented well.
- CPU, CUDA and OpenCL supported. OpenCL is synced with the CUDA code in version 0.20 and gives the same results as the CPU in all memory usage modes.


Capabilities:
- Analysis on CPU and GPU
- Auto balancing of optimal settings to guarantee best performance on given hardware with given data
- Direct hits are detected and therefore not analyzed on GPU.
- Reliable time estimation for long running analysis
- Building hash tables and save to disk for re-use (using custom binary format)
- Does use hash lookups for fast presized pattern matching and calculates the offsize head and tail on the fly.
- Can run on multiple hosts in parallel, using shared network storage for communication. This way, supercomputer clusters can be used (64+ GPU nodes (2 CUDA cards per node) tested). Workload is automatically distributed.
- Is used for DNA analysis, but can be used to analyze any type of data that can be represented as a sequence of bytes.
- Use a configuration file to set parameters and file locations. Override parameters using commandline arguments.


