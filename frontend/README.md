# SENTINEL-X dashboard

React, TypeScript, and Vite provide the Overview, Security Analytics, Endpoints, Events, and System Health views. Endpoint and event rows come from deterministic backend development fixtures and are labeled as synthetic throughout the UI. They are not live telemetry. Endpoint and event detail routes show fixture metadata and structured event fields; endpoint status means a sample registration exists and does not indicate connectivity. Missing metadata is shown as unavailable. Liveness and readiness always use the backend's real health routes; request failures are shown as unavailable.

`/endpoints` supports search by endpoint ID or hostname and bounded pagination; `/endpoints/:endpointId` shows available metadata and associated events. `/events` supports combined ID/type search, event type and severity filters, UTC date bounds, and pagination; `/events/:eventId` displays the event fields and safely escaped JSON payload. Filters and page are stored in the URL. Backend query details and the synthetic-data boundary are documented in [Endpoint and event exploration](../docs/architecture/endpoint-event-exploration.md).

`/analytics` shows aggregate metrics from one consistent filtered event set. Date range, event type, severity, and endpoint filters are applied together. Distribution categories link to the matching filtered Events view. The API returns aggregate-only data from the development fixtures; details and bucket rules are in [Security analytics](../docs/architecture/security-analytics.md).

## Commands

```sh
npm install
npm run dev
npm run typecheck
npm test
npm run build
```

Use the Node.js version in [`.nvmrc`](.nvmrc) (24.24.0). Set `VITE_SENTINEL_API_URL` before starting Vite to override the API base URL; the default is `http://localhost:8000/api/v1`. This value is public browser configuration. Never put credentials or other secrets in `VITE_*` variables. No npm lockfile or frontend lint configuration is currently checked in; installs resolve within the manifest's version ranges and there is no `npm run lint` command.

From PowerShell, with the backend running on port 8000:

```powershell
Set-Location frontend
$env:VITE_SENTINEL_API_URL = "http://localhost:8000/api/v1"
npm install
npm run dev
```

Open `http://localhost:5173`. To use a different frontend origin, add that exact origin to the backend's development-only `SENTINEL_CORS_ORIGINS` JSON array. See the root [development guide](../docs/DEVELOPMENT.md).

For the loopback-only Compose stack and its synthetic-data boundary, see the root [deployment guide](../docs/DEPLOYMENT.md). This development server and its sample data are not a production telemetry console.
