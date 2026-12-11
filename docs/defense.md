# Project presentation and defense outline

1. **Problem:** a line robot must be configurable across common sensors and motor drivers.
2. **Architecture:** Arduino sketch handles real-time sensing and motor safety; localhost React app handles profiles, validation and telemetry; Web Serial carries short commands.
3. **Algorithm:** calibrated centroid, PID steering, hand-rule junction choice, route reduction and replay.
4. **Demo:** simulation scenarios, invalid pin rejection, configuration export/import, then hardware only after wiring checks.
5. **Evidence:** show `npm test`, `npm run build`, Arduino CLI compile logs, and physical test notes separately.
6. **Limits:** no arbitrary cyclic maze guarantee, no encoder feedback, timed turns require tuning, physical qualification pending.

Likely questions: Why EEPROM? It retains runtime settings across power cycles. Why validate twice? Browser input is not trustworthy and serial users can bypass it. Why local? It works without network access and keeps configuration on the operator's computer. Why a sustained finish marker? A brief full-width intersection could otherwise end the run.
