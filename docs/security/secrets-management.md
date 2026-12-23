# Secrets management

Use environment-based configuration for local development and an approved secret manager for deployed environments. `.env.example` contains names and a replaceable local placeholder only; `.env` is ignored. Never commit passwords, tokens, private keys, certificates with private material, database dumps, or CI credentials. Avoid logging settings, DSNs, request authorization headers, or evidence contents. Rotate any credential that may have been exposed.
