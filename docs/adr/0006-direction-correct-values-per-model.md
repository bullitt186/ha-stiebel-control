# ADR-0006: Direction: correct values per model, new models from their owners

- **Status:** Accepted
- **Date:** 2026-12-24

## Context

`docs/SCOPE.md` left the direction open. Most requests are about another model or a wrong value on a model the maintainer does not
own, and the people who report them often bring readings and code.

## Decision

We will put correct values on supported models first. New models come as pull requests from owners who tested them on their unit.
A cloud service and heating strategies in the firmware are out of scope.

## Consequences

A model without an owner who tests it is not added. Verified corrections go ahead of new functions. Optimisation stays possible in
Home Assistant with the values and controls the firmware offers.

## Alternatives considered

- As many models as possible, built without the unit: more reach, but behaviour nobody has checked.
- More control and optimisation in the firmware: more risk on other people's heating.
