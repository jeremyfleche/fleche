<div align="center">

<img src="assets/fleche-header.svg" height="72" alt="Flèche">

**A UCI chess engine written from scratch in C++.**

[![CI](https://github.com/jeremyfleche/fleche/actions/workflows/ci.yml/badge.svg)](https://github.com/jeremyfleche/fleche/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/jeremyfleche/fleche?include_prereleases&sort=semver)](https://github.com/jeremyfleche/fleche/releases)
[![License: GPL v3](https://img.shields.io/badge/license-GPLv3-blue.svg)](LICENSE)

</div>

## Build

Requires a C++20 compiler and `make`.

```sh
git clone https://github.com/jeremyfleche/fleche.git
cd fleche
make
```

## Usage

Flèche speaks the UCI protocol: add the `fleche` binary as an engine in any chess GUI (Cute Chess, Arena, En Croissant…).

## Development

```sh
make test     # run the unit tests
make perft    # check move generation
```