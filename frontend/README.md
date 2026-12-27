# SENTINEL-X dashboard

React, TypeScript, and Vite provide the Overview, Endpoints, Events, and System Health views. Endpoint and event rows come from deterministic backend development fixtures and are labeled as synthetic throughout the UI. They are not live telemetry. Liveness and readiness always use the backend's real health routes; request failures are shown as unavailable.

## Commands

```sh
npm install
npm run dev
npm run typecheck
npm test
npm run build
```

Node.js 20.19+ is required by the selected Vite line. Set `VITE_SENTINEL_API_URL` before starting Vite to override the API base URL; the default is `http://localhost:8000/api/v1`. This value is public browser configuration. Never put credentials or other secrets in `VITE_*` variables.

From PowerShell, with the backend running on port 8000:

```powershell
Set-Location frontend
$env:VITE_SENTINEL_API_URL = "http://localhost:8000/api/v1"
npm install
npm run dev
```

Open `http://localhost:5173`. To use a different frontend origin, add that exact origin to the backend's development-only `SENTINEL_CORS_ORIGINS` JSON array. See the root [development guide](../docs/DEVELOPMENT.md).
