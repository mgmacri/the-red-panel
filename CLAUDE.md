# Working rules for this repository

These rules come from the project owner and apply to every change, by any person or agent.

## 1. No hardcoded content

Content and configuration live in data, never in code. This follows the Microsoft ISE Engineering Fundamentals
Playbook: non-functional requirements, maintainability ("Configurability: the software allows configuration through
external files or settings rather than hard-coded values") and automated testing ("Parameterize everything").

- Factory sounds, patterns, songs, kits and any other musical content are data files, loaded by the same code that
  loads a saved project. Code does not build content.
- Tests build their own inputs from fixtures under `tests/fixtures/`. Tests never depend on factory content.
- Constants that are physics or protocol (sample rates, a filter's maths, the SDK's event codes) are not content. Name
  them, and say where each number comes from.
- The only exception is a hard requirement from the owner, or a platform constraint that makes data impossible. Either
  one is written down in an ADR before the code is written, with the constraint stated.

## 2. Say so loudly when a standard is broken

If a change would break a fundamental standard (this file, the ISE playbook, SOLID, the project's ADRs), stop and say
so plainly and in detail before doing it: which standard, where, why it seems necessary, and the alternative. Do not
bury it in a summary. The same applies when finding an existing violation.

## 3. Nothing becomes a default until the owner has accepted it

Definition of done (ISE playbook: "The feature is signed off by the product owner"): anything a user meets by default,
such as the demo that PLAY starts, a factory sound or a default setting, is done only when the owner has listened to or
used it and accepted it. Measurement and tests are necessary but not sufficient.
