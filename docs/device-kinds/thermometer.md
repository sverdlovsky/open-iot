# Kind: thermometer

- Status: Draft — schema details are finalized with implementation.
- Stage: 1

## Purpose

The first devices are an indoor thermometer and an outdoor thermometer. Both use the `thermometer` kind. Their readings are displayed together in the weather/temperature widget on the frontend.

## Telemetry

A thermometer telemetry dictionary contains measurements sampled by the device. Temperature and humidity are expected in the same telemetry packet:

```json
{
  "temperature": 22.4,
  "humidity": 45
}
```

Exact key names, units, precision, and optional fields must be finalized when the thermometer firmware and frontend widget are implemented, then recorded here. The server stores the dictionary without interpreting it.

## State

The control/state dictionary for thermometers is not defined yet. The common snapshot still returns both `state` and `telemetry`; a sensor with no controllable parameters may return an empty object. Any future parameters must be documented here.

## Direct API

A client probes each thermometer with `GET /v1/snapshot` and receives current `state` and `telemetry`. The weather widget combines the two thermometer result sets. The indoor/outdoor distinction and exact widget mapping are finalized with the frontend implementation.

## Server behavior

The server stores `kind = "thermometer"`, applies no kind-specific validation to telemetry in Stage 1, and returns the kind string in device metadata. The frontend selects the thermometer presentation based on this string.
