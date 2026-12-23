# Security policy

SENTINEL-X is an early development project. It is not production-ready and should not be deployed as an endpoint protection product.

## Reporting a vulnerability

Do not put vulnerabilities, credentials, endpoint telemetry, memory captures, or exploit artifacts in public issues. Use GitHub’s private vulnerability reporting for this repository if it is enabled; otherwise contact the maintainers privately through the repository owner’s published channel. Include affected commit/version, impact, safe reproduction details, and suggested mitigation. Do not include real customer or endpoint data.

## Sensitive data

Never commit `.env` files, tokens, private keys, memory dumps, or forensic evidence. Report suspected secret exposure privately and rotate the credential. See `docs/security/` for design requirements.

## Scope

All endpoint testing must be authorized and conducted in a suitable lab. High-impact response actions and kernel code are not part of the current phase.
