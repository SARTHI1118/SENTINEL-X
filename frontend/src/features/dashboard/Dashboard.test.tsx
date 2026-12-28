import { cleanup, fireEvent, render, screen, waitFor } from "@testing-library/react";
import { MemoryRouter, Route, Routes } from "react-router-dom";
import { afterEach, describe, expect, it, vi } from "vitest";
import { DashboardLayout } from "./DashboardLayout";
import { EndpointsPage } from "./EndpointsPage";
import { EventsPage } from "./EventsPage";
import { OverviewPage } from "./OverviewPage";
import { SecurityAnalyticsPage } from "./SecurityAnalyticsPage";
import { SystemHealthPage } from "./SystemHealthPage";

const endpoint = { id: "ep-1", agent_id: "sample-agent-001", hostname: "lab-windows-01", platform: "Windows", platform_version: "11 Enterprise", agent_version: null, registered_at: null, last_seen_at: "2026-12-27T09:42:00Z", status: "registered" };
const event = { id: "ev-1", timestamp: "2026-12-27T09:42:00Z", event_type: "process", severity: null, endpoint_id: "ep-1", endpoint_hostname: "lab-windows-01", summary: "Process started: powershell.exe", details: "Synthetic detail.", payload: { process: { action: "start", pid: 1840 } } };
const endpointPage = { data_mode: "synthetic", items: [endpoint], page: 1, page_size: 10, total: 1, total_pages: 1 };
const eventPage = { data_mode: "synthetic", items: [event], page: 1, page_size: 10, total: 1, total_pages: 1 };
const analytics = {
  data_mode: "synthetic", registered_sample_endpoints: 3, total_events: 4, time_bucket_seconds: 3600, untimed_events: 0,
  severity_distribution: [
    { key: "informational", label: "informational", count: 0, percentage: 0 },
    { key: "low", label: "low", count: 0, percentage: 0 },
    { key: "medium", label: "medium", count: 1, percentage: 25 },
    { key: "high", label: "high", count: 0, percentage: 0 },
    { key: "critical", label: "critical", count: 0, percentage: 0 },
    { key: "not_defined", label: "Not defined", count: 3, percentage: 75 },
  ],
  event_type_distribution: [
    { key: "process", label: "process", count: 1, percentage: 25 },
    { key: "network", label: "network", count: 1, percentage: 25 },
    { key: "authentication", label: "authentication", count: 1, percentage: 25 },
    { key: "detection", label: "detection", count: 1, percentage: 25 },
  ],
  endpoint_distribution: [
    { key: "ep-1", label: "lab-windows-01", count: 2, percentage: 50 },
    { key: "ep-2", label: "lab-linux-01", count: 1, percentage: 25 },
    { key: "ep-3", label: "lab-windows-02", count: 1, percentage: 25 },
  ],
  timeline: [{ timestamp: "2026-12-27T08:00:00Z", count: 1 }, { timestamp: "2026-12-27T09:00:00Z", count: 3 }],
};

function mockApi(responses: Record<string, unknown | Error>) {
  vi.stubGlobal("fetch", vi.fn(async (input: RequestInfo | URL) => {
    const path = new URL(String(input)).pathname;
    const result = responses[path];
    if (result instanceof Error) throw result;
    if (result === undefined) return new Response("not found", { status: 404 });
    return new Response(JSON.stringify(result), { status: path.endsWith("/ready") && (result as { status?: string }).status === "not_ready" ? 503 : 200 });
  }));
}

function renderDashboard(path: string) {
  return render(<MemoryRouter initialEntries={[path]}><Routes><Route element={<DashboardLayout />}>
    <Route path="/" element={<OverviewPage />} /><Route path="/endpoints" element={<EndpointsPage />} /><Route path="/endpoints/:endpointId" element={<EndpointsPage />} />
    <Route path="/analytics" element={<SecurityAnalyticsPage />} />
    <Route path="/events" element={<EventsPage />} /><Route path="/events/:eventId" element={<EventsPage />} />
    <Route path="/system-health" element={<SystemHealthPage />} />
  </Route></Routes></MemoryRouter>);
}

afterEach(() => { cleanup(); vi.unstubAllGlobals(); });

describe("dashboard views", () => {
  it("shows navigation and sample overview data", async () => {
    mockApi({ "/api/v1/endpoints": endpointPage, "/api/v1/events": eventPage, "/api/v1/health/live": { status: "alive" }, "/api/v1/health/ready": { status: "ready", database: "available" } });
    renderDashboard("/");
    expect(screen.getByRole("navigation", { name: "Main navigation" })).toBeVisible();
    expect(await screen.findByText(event.summary)).toBeVisible();
    expect(screen.getByText("SYNTHETIC SAMPLE")).toBeVisible();
  });

  it("lists endpoints and navigates to metadata and associated events", async () => {
    mockApi({ "/api/v1/endpoints": endpointPage, "/api/v1/endpoints/ep-1": endpoint, "/api/v1/endpoints/ep-1/events": { ...eventPage, total: 1 } });
    renderDashboard("/endpoints");
    fireEvent.click(await screen.findByRole("link", { name: endpoint.hostname }));
    expect(await screen.findByText("Registered sample record (connectivity is unknown)")).toBeVisible();
    expect(screen.getByText("Agent version").parentElement).toHaveTextContent("Unavailable");
    expect(screen.getByRole("link", { name: "Process started: powershell.exe" })).toBeVisible();
  });

  it("paginates endpoints while preserving the active search query", async () => {
    const fetchMock = vi.fn(async (input: RequestInfo | URL) => {
      const url = new URL(String(input));
      return new Response(JSON.stringify({ ...endpointPage, page: Number(url.searchParams.get("page") ?? 1), total_pages: 2 }));
    });
    vi.stubGlobal("fetch", fetchMock);
    renderDashboard("/endpoints?q=lab-windows&page=1");
    fireEvent.click(await screen.findByRole("button", { name: "Next" }));
    await waitFor(() => {
      const url = String(fetchMock.mock.calls.at(-1)?.[0]);
      expect(url).toContain("q=lab-windows"); expect(url).toContain("page=2");
    });
    expect(await screen.findByText("Page 2 · 1 records")).toBeVisible();
  });

  it("combines event search and filters and displays structured details safely", async () => {
    const fetchMock = vi.fn(async (input: RequestInfo | URL) => {
      const url = new URL(String(input));
      return new Response(JSON.stringify(url.pathname.endsWith("/ev-1") ? event : eventPage));
    });
    vi.stubGlobal("fetch", fetchMock);
    renderDashboard("/events");
    fireEvent.change(await screen.findByLabelText("Search event ID or type"), { target: { value: "process" } });
    fireEvent.change(screen.getByLabelText("Event type"), { target: { value: "process" } });
    fireEvent.change(screen.getByLabelText("Severity"), { target: { value: "medium" } });
    fireEvent.change(screen.getByLabelText("From"), { target: { value: "2026-12-27" } });
    fireEvent.change(screen.getByLabelText("Through"), { target: { value: "2026-12-28" } });
    fireEvent.click(screen.getByRole("button", { name: "Apply filters" }));
    await waitFor(() => {
      const url = String(fetchMock.mock.calls.at(-1)?.[0]);
      expect(url).toContain("q=process"); expect(url).toContain("event_type=process"); expect(url).toContain("severity=medium");
      expect(url).toContain("start=2026-12-27T00%3A00%3A00Z");
      expect(url).toContain("end=2026-12-28T23%3A59%3A59.999Z");
    });
    fireEvent.click(await screen.findByRole("link", { name: event.summary }));
    expect(await screen.findByText(/"pid": 1840/)).toBeVisible();
    expect(screen.getByText("Not defined")).toBeVisible();
  });

  it("shows empty and API error states", async () => {
    mockApi({ "/api/v1/endpoints": { ...endpointPage, items: [], total: 0, total_pages: 0 } });
    const view = renderDashboard("/endpoints");
    expect(await screen.findByRole("status")).toHaveTextContent("No sample endpoints match these filters.");
    view.unmount();
    mockApi({ "/api/v1/events": new Error("offline") });
    renderDashboard("/events");
    expect(await screen.findByRole("alert")).toHaveTextContent("offline");
  });

  it("shows backend readiness failures", async () => {
    mockApi({ "/api/v1/health/live": { status: "alive" }, "/api/v1/health/ready": { status: "not_ready", database: "unavailable" } });
    renderDashboard("/system-health");
    expect(await screen.findByText("Database: unavailable")).toBeVisible();
  });

  it("renders reconciled analytics and navigates from a chart category to filtered events", async () => {
    mockApi({ "/api/v1/analytics": analytics, "/api/v1/endpoints": endpointPage, "/api/v1/events": eventPage });
    renderDashboard("/analytics");
    expect(await screen.findByText("REGISTERED SAMPLE ENDPOINTS")).toBeVisible();
    expect(screen.getByText("EVENTS IN FILTER").parentElement).toHaveTextContent("4");
    expect(screen.getByRole("img", { name: "Event activity over time in 1-hour buckets" })).toBeVisible();
    expect(screen.getByRole("link", { name: "Not defined: 3 events, 75.00 percent" })).toBeVisible();
    fireEvent.click(screen.getByRole("link", { name: "process: 1 event, 25.00 percent" }));
    expect(await screen.findByRole("heading", { name: "Events" })).toBeVisible();
    expect(screen.getByLabelText("Event type")).toHaveValue("process");
    fireEvent.click(screen.getByRole("link", { name: /Security analytics/ }));
    fireEvent.click(await screen.findByRole("link", { name: "lab-windows-01: 2 events, 50.00 percent" }));
    expect(await screen.findByLabelText("Endpoint ID")).toHaveValue("ep-1");
  });

  it("applies shared date, type, severity and endpoint filters to one analytics request", async () => {
    const fetchMock = vi.fn(async (input: RequestInfo | URL) => {
      const url = new URL(String(input));
      return new Response(JSON.stringify(url.pathname.endsWith("/endpoints") ? endpointPage : analytics));
    });
    vi.stubGlobal("fetch", fetchMock);
    renderDashboard("/analytics");
    fireEvent.change(await screen.findByLabelText("From (UTC)"), { target: { value: "2026-12-27" } });
    fireEvent.change(screen.getByLabelText("Through (UTC)"), { target: { value: "2026-12-28" } });
    fireEvent.change(screen.getByLabelText("Event type"), { target: { value: "network" } });
    fireEvent.change(screen.getByLabelText("Severity"), { target: { value: "not_defined" } });
    await screen.findByRole("option", { name: "lab-windows-01" });
    fireEvent.change(screen.getByLabelText("Endpoint"), { target: { value: "ep-1" } });
    fireEvent.click(screen.getByRole("button", { name: "Apply filters" }));
    await waitFor(() => {
      const analyticsRequest = String(fetchMock.mock.calls.map(([url]) => String(url)).find((url) => url.includes("/analytics?")));
      expect(analyticsRequest).toContain("event_type=network");
      expect(analyticsRequest).toContain("severity=not_defined");
      expect(analyticsRequest).toContain("endpoint_id=ep-1");
      expect(analyticsRequest).toContain("start=2026-12-27T00%3A00%3A00Z");
      expect(analyticsRequest).toContain("end=2026-12-28T23%3A59%3A59.999Z");
    });
  });

  it("shows empty and error states for analytics", async () => {
    const empty = { ...analytics, total_events: 0, severity_distribution: analytics.severity_distribution.map((row) => ({ ...row, count: 0, percentage: 0 })), event_type_distribution: [], endpoint_distribution: [], timeline: [] };
    mockApi({ "/api/v1/analytics": empty, "/api/v1/endpoints": endpointPage });
    const view = renderDashboard("/analytics");
    expect(await screen.findByText("No timestamped events match these filters.")).toBeVisible();
    expect(screen.getByText("No events match these filters.")).toBeVisible();
    expect(screen.getByText("No endpoints have matching events.")).toBeVisible();
    view.unmount();
    mockApi({ "/api/v1/analytics": new Error("analytics offline"), "/api/v1/endpoints": endpointPage });
    renderDashboard("/analytics");
    expect(await screen.findByRole("alert")).toHaveTextContent("analytics offline");
  });
});
