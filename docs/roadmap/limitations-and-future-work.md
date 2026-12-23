# Limitations and future work

Current limitations: no functional endpoint telemetry, authentication, ingestion, detections, incident management, response, or production deployment. The native Windows executable is a build stub. The event schemas define intended shapes but not source coverage. PostgreSQL is configured but has not been exercised here.

Future work includes tested Windows user-mode collectors, Linux Audit/eBPF, rule validation and false-positive measurement, secure enrollment, evidence-controlled memory analysis, and kernel telemetry only where a documented coverage gap justifies its risk. Any capability remains explicitly planned until implemented and tested.
