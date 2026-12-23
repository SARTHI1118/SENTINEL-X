# Secure communication

Agent-to-backend transport is planned to use TLS. The design must specify server identity validation, unique agent credentials, enrollment, rotation/revocation, replay/duplicate behavior, request bounds, and safe reconnect/backpressure. Never disable certificate validation for convenience. Browser-to-backend transport must use HTTPS outside local development. Transport security does not replace event schema validation or response authorization.
