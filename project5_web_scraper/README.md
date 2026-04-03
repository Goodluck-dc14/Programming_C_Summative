# Multi-threaded Web Scraper

A C program that fetches web pages in parallel using POSIX threads.

## Features
- Parallel downloading using pthreads
- Saves each page to a separate file
- Basic error handling for unreachable URLs
- Thread-safe file operations

## Dependencies
- libcurl (install: sudo apt-get install libcurl4-openssl-dev)
- pthreads

## Compilation
gcc -Wall -Werror -Wextra -pedantic -o scraper web_scraper.c -lcurl -lpthread

## Usage
./scraper urls.txt