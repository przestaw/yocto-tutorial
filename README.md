# Yocto for C++ developers: a quote terminal

[Course map](docs/yocto/index.md) · [Polski](README.pl.md)

Start with [lesson M1.01](docs/yocto/01-foundations/00-quotes.md). Use the same tags for both languages. From M3, issue a local certificate as in [lesson M3.02](docs/yocto/03-product/11-https.md). Keep it out of Git.

```bash
kas build kas.yml:kas/trading-screen.yml
kas shell kas.yml:kas/trading-screen.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

- [m1-first-image](https://github.com/przestaw/yocto-tutorial/tree/m1-first-image)
- [m2-service](https://github.com/przestaw/yocto-tutorial/tree/m2-service)
- [m3-product](https://github.com/przestaw/yocto-tutorial/tree/m3-product)
- [m4-arm64](https://github.com/przestaw/yocto-tutorial/tree/m4-arm64)
- [m5-release](https://github.com/przestaw/yocto-tutorial/tree/m5-release)
- [m5-1-updates](https://github.com/przestaw/yocto-tutorial/tree/m5-1-updates)
- [m5-2-tests](https://github.com/przestaw/yocto-tutorial/tree/m5-2-tests)
