.PHONY: help backend-test backend-lint frontend-test frontend-typecheck frontend-build

help:
	@echo "Use the component commands documented in backend/README.md and frontend/README.md."

backend-test:
	cd backend && python -m pytest

backend-lint:
	cd backend && python -m ruff check .

frontend-test:
	cd frontend && npm test

frontend-typecheck:
	cd frontend && npm run typecheck

frontend-build:
	cd frontend && npm run build
