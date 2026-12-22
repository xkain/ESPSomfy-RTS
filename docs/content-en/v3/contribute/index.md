---
fr_source: 98a8addb2ab4
---

# Contribute

ESPSomfy-RTS also grows from what its users bring to it. Two contributions require neither
compiling the firmware nor writing code: **a language** for the interface, and **a virtual
remote** that looks like yours. A text editor, Python 3 and a browser are enough.

| Contribution | What you provide | Page |
|---|---|---|
| A language | a JSON file of translations | [Create a language pack](language-pack.md) |
| A virtual remote | an SVG drawing and the description of its buttons | [Draw a virtual remote](draw-a-virtual-remote.md) |

Both are first tried on your own controller, without flashing anything.

To change the firmware itself, [Build the firmware](build.md) explains how to build it and
install it from the sources.

## Proposing your work { #propose }

The v3 repository is [xkain/ESPSomfy-RTS](https://github.com/xkain/ESPSomfy-RTS). A contribution
is proposed there through a *pull request*:

1. create a copy of the repository (*fork*) on GitHub;
2. add your files, in the locations each page describes;
3. run the checks given on each page;
4. open the *pull request* toward the `main` branch.

The project is licensed under **AGPL-3.0-or-later**, virtual remotes included: what you propose
is published under the same license.

To report a defect or ask a question, open an *issue* on the same repository instead.

## Related pages { #related }

* [Manage languages](../controller/preferences/languages.md)
* [Virtual remote](../dashboard/virtual-remote.md)
