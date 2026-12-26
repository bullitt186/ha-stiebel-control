# Scope

What this project is for, so contributions go in the same direction. Changing this file is a
maintainer decision, recorded as an ADR in the same pull request (PR hygiene checks this).

## Purpose

Owners of Stiebel Eltron and Tecalor heat pumps want to see and control their heat pump in Home
Assistant without the manufacturer's gateway. This project is ESPHome firmware for an ESP32 that
joins the heat pump's internal CAN bus (Elster protocol) as a bus member, polls the signals of the
configured model, publishes them to Home Assistant through MQTT discovery and writes selected
settings back.

## In scope

- Heat pump models with a Stiebel Eltron / Tecalor manager on the Elster CAN bus (see the model
  table in the [README](../README.md#supported-models)); a new model is a request table, a profile
  and a smoke manifest ([ADR-0002](adr/0002-model-differences-in-one-compile-time-profile.md)).
- The two supported hardware variants: ESP32-S3 with the built-in CAN controller and a classic
  ESP32 with an MCP2515, each with WiFi or W5500 Ethernet.
- Reading signals, calculated values (COP, Delta T, compressor statistics, fault text) and
  writable settings with read-back, including SG Ready and WPMW II time programs.
- Home Assistant helpers, dashboards and diagnostic tools for the bus (bus scan, raw CAN stream).
- Entity names in German and English.

## Out of scope

- Pre-built firmware binaries: the firmware is compiled with the user's own credentials, so
  binaries built in CI would carry placeholders (see the release job in `.github/workflows/ci.yml`).
- Writes that are not verified on a real unit of the model: they stay behind a model flag that is
  off until checked ([ADR-0002](adr/0002-model-differences-in-one-compile-time-profile.md)).
- A cloud service, or anything that needs data outside the home.
- Heating strategies and optimisation, for example by electricity price: the firmware provides values and controls, the logic
  belongs in Home Assistant.
- Other heat pump brands or other bus protocols: Open: to be decided by the maintainer.

## Direction

Correct values for each supported model ([ADR-0006](adr/0006-direction-correct-values-per-model.md)): signals, units, counters
and COP match the unit's display. New models are welcome from people who own the unit, measure and test on it and open the pull
request; the maintainer reviews them but does not build models he cannot check.

## Principles

- Protocol values come from a source (signal table, manuals, recorded frames), never from
  guessing; unverified model behaviour stays off.
- One firmware for all models: model differences live only in the compile-time profile, and a
  user switches models with one line in `heatingpump.yaml`.
- Local only: the device talks to the heat pump bus and to Home Assistant (MQTT and the ESPHome
  API); `read_only: "true"` guarantees it never writes to the heat pump.
- Flash and RAM use stay below 50 % on both board variants.
- Signal protocol names and option values written to the bus stay German in every language.
