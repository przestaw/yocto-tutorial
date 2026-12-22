---
title: M2. Your layer and application
---

# M2. Your layer and application

We'll build the UDP receiver with CMake, add its package to the image and check that systemd starts it under its own account at boot. First we need a layer for our recipes.

- [M2.01. Your layer: `create-layer` and `layer.conf`](04-layer.md)
- [M2.02. A recipe for the C++ receiver](05-receiver.md)
- [M2.03. Licenses](06-licenses.md)
- [M2.04. systemd](07-systemd.md)
- [M2.05. Dependencies, `PACKAGECONFIG`, `-dev` and `-dbg` packages](08-packages.md)
- [M2.06. Services without root](09-users.md)

[M2. Start udp-listener at boot](milestone.md) · [Course map](../index.md)
