"""Shared API exception definitions."""


class ServiceUnavailableError(RuntimeError):
    """Raised internally when a required service cannot serve a request."""
