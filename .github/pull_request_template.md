<!-- Managed by repo-kit. Definition of Done: CONTRIBUTING.md. Tick only what you did; explain anything left unticked. -->

## What and why

Closes #  <!-- the issue marked `accepted`; code from outside contributors needs one -->

## Fit

<!-- How this fits docs/SCOPE.md. A change of the scope needs an ADR. -->

## Design

<!-- Behaviour that changes, modules and interfaces involved. Link the ADR if one was added or changed. -->

## Tests

<!-- Which tests cover this and where the expected values come from. For a bug fix: the regression test that failed before. -->

## Checklist

- [ ] Fits `docs/SCOPE.md`; linked issue is `accepted` (or the change is a small fix)
- [ ] One topic; no unrelated changes
- [ ] Tests added or updated; they fail without this change
- [ ] Docs, examples and `CHANGELOG.md` (`[Unreleased]`, written for users) updated
- [ ] ADR added or updated in `docs/adr/`, or not needed (see `AGENTS.md`)
- [ ] Fast check passes; full check passes where the change can affect it
- [ ] Auto-merge set (merges when the PR profile is green); not on a release pull request
- [ ] Release pull request only: release profile green, tested on a test instance (where, what), ADRs and decisions since the last release listed
- [ ] No secrets, personal data or generated files
- [ ] Breaking change or hardware claim: called out above, with evidence and upgrade notes

## Made with a coding agent?

<!-- Optional: which agent, and what you checked yourself. -->
