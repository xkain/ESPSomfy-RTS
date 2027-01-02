# Contributing to ESPSomfy-RTS

[🇫🇷 Version française](CONTRIBUTING_fr.md)

Thank you for wanting to help. This page explains how to propose a change, and what is checked before
it is accepted.

| You want to… | Where to start |
|---|---|
| Ask a question | the [discussions](https://github.com/xkain/ESPSomfy-RTS/discussions) |
| Report a bug or suggest an idea | an [issue](https://github.com/xkain/ESPSomfy-RTS/issues/new/choose) |
| Report a security vulnerability | a [private report](https://github.com/xkain/ESPSomfy-RTS/security/advisories/new), never a public issue |
| Add a language | [Create a language pack](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/contribute/language-pack/) |
| Add a virtual remote | [Draw a virtual remote](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/contribute/draw-a-virtual-remote/) |
| Change the firmware or the interface | the rest of this page |

Write in French or in English. In French, "tu" and "vous" are both fine: I will answer the way you
write to me. What matters is courtesy and getting along. Anyone who is aggressive will be excluded from
the project.

## Before you code

- **Open an issue first** for a new feature, or for a change to the interface, the radio protocol or
  the backup format. Agreeing beforehand avoids work that is turned down at the end.
- **A small fix, a language or a virtual remote** can go straight to a pull request.
- **Until v3.0.0 is released, only fixes are merged.** New features can be discussed, but will wait
  for the next version.
- **Board presets** are reserved for generic, commercially available boards. A homemade or
  small-series board is set up by hand in the interface.

## The pull request

- **One topic per pull request**, to the `main` branch. No reformatting or cleanup unrelated to the
  topic.
- **The title and the commits are in English.** The title states the effect for the user, for example
  *Keep the stop of a move when a sensor frame arrives*.
- **The description**, in French or in English, states:
  - what changes, and why;
  - what you tested, with the board and the motor used;
  - what you did **not** test.
- **You answer for your code.** You have read it through and can explain it, whatever tool helped
  write it.

Not having been able to test on a real board is no reason for refusal. Not saying so is. In any case,
it is better to have tested what you propose.

### If an AI wrote some of the code

AI is a good tool, but it still makes things up: a function that does not exist, an assumed behaviour,
a test that was never run. So its work always has to be checked.

- **Say so in the description**, and name the parts concerned. This is no reason for refusal. All code
  is reviewed before it is merged, wherever it comes from.
- **Check before you propose**: read every line, build, and only report as tested what you have seen
  working. The maintainer's review does not replace yours.
- **No AI as co-author**: remove `Co-Authored-By: Claude` or similar lines from the commits, and
  *Generated with…* mentions from the description. You are the author.
- **No assembly-line pull requests.** An AI produces ten in an hour; reviewing and trying them takes
  days for one person, who is not a machine. Propose a few at a time, starting with the most useful
  one, and wait for feedback before sending more.
- **No automated submissions.** A pull request opened by a bot, or without anyone having observed the
  problem and read the code, is closed without review.

## The code

- **It builds at least for `esp32`**: `pio run -e esp32`. The other boards are built automatically when
  the pull request is opened. Setting up the tools is described in
  [Build the firmware](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/contribute/build/).
- **Build checks are not to be bypassed.** When one of them stops the build,
  [tools/README.md](tools/README.md#when-the-build-stops) says what to do.
- **Flash memory is tight.** No new library without prior agreement. For a new feature, state how many
  KB it adds.
- **No blocking network call in the main loop**: it delays the radio and can restart the controller.
- **Existing settings survive the update.** Mention in the description any field added to the stored
  data.
- **Do not edit `data/`**: this folder is rebuilt on every build. The interface sources are in
  `data-dev/`.
- **Comments are short**, and reserved for pitfalls the code does not show. Avoid walls of text.

## Texts and documentation

- **No hard-coded text in the interface.** Every text is a key, present in all the files of `locales/`.
  Point out the translations that were not proofread by someone who speaks the language.
- **In French, the interface says "équipement"**, never "volet" (shutter): it also controls awnings,
  gates and lights.
- **A visible change updates the documentation**, in French (`docs/content/`) and in English
  (`docs/content-en/`). If you only write one of the two languages, say so: the other will be
  completed.

## The review

The project is maintained in spare time: an answer can take a few days.

A pull request can be accepted, sent back with requested changes, turned down, or reworked in another
form. In every case, the reason is given.

## Where your name appears

Once your contribution is merged, your GitHub username is added to:

| Where | What is shown |
|---|---|
| The controller's interface | **System**, **About** tab, **Project contributors** tile, with a link to your profile |
| The [project website](https://xkain.github.io/ESPSomfy-RTS/#contributeurs) | your avatar, a link to your profile and a summary of what you contributed |
| The French and English READMEs | your username, in the acknowledgements |
| The [AUTHORS](AUTHORS) file | your username, in the list of contributors |

You do not have to edit anything yourself: the maintainer takes care of it. In the interface, your
name arrives with the next firmware version. If you would rather not be named, or be named
differently, say so in the pull request.

## The license

Your contribution is published under the project's license, [AGPL-3.0-or-later](LICENSE), with its
[attribution terms](LICENSE.ADDITIONAL-TERMS). By proposing it, you confirm that you have the right to
publish it this way.

- Existing attributions stay in place.
- Every new code file carries the license header: `python3 tools/apply_spdx.py` lists those that do
  not.

---

This may look like a lot of rules. A clear framework saves everyone time, and that is what helps the
project move forward more easily. Thank you for following them, and thank you for your help.
