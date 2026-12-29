# ADR-0007: The reboot time-out of the native API is a substitution

- **Status:** Accepted
- **Date:** 2026-12-24

## Context

`common.yaml` set `api: reboot_timeout: 15min`. The firmware publishes its entities over MQTT, so a setup can work without ever
connecting a native API client. Such a device restarts every 15 minutes and its entities are unavailable for some seconds
([#190](https://github.com/bullitt186/ha-stiebel-control/issues/190)). ESPHome documents that `0s` switches this restart off
([`api:` configuration](https://esphome.io/components/api/#configuration-variables)).

## Decision

We will expose this one value as the substitution `api_reboot_timeout` with the default `15min`. It is a user setting, not a
model or board property. Other time-outs stay fixed.

## Consequences

Existing configurations behave as before. The substitution name is now part of the public configuration. Who sets `0s` gives up
the restart as a way out of a hanging native API.

## Alternatives considered

- `0s` as the default: changes the behaviour of every installation.
- An optional package that overrides `api:`: one more file for a single value that a substitution covers.
