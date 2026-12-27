import { cleanup, fireEvent, render, screen, waitFor, within } from "@testing-library/react";
import { MemoryRouter, Route, Routes } from "react-router-dom";
import { afterEach, describe, expect, it, vi } from "vitest";
import { DashboardLayout } from "./DashboardLayout";
import { EndpointsPage } from "./EndpointsPage";
import { EventsPage } from "./EventsPage";
import { OverviewPage } from "./OverviewPage";
import { SystemHealthPage } from "./SystemHealthPage";

const endpoints = {
  data_mode: "synthetic",
  items: [{ id: "ep-1", agent_id: "sample-agent-001", hostname: "lab-windows-01", platform: "Windows", platform_version: "11 Enterprise", last_seen_at: "2026-12-27T09:42:00Z" }],
};
const events = {
  data_mode: "synthetic",
  items: [{ id: "ev-1", timestamp: "2026-12-27T09:42:00Z", event_type: "process", endpoint_id: "ep-1", endpoint_hostname: "lab-windows-01", summary: "Process started: powershell.exe", details: "Synthetic detail." }],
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
    <Route path="/" element={<OverviewPage />} /><Route path="/endpoints" element={<EndpointsPage />} />
    <Route path="/events" element={<EventsPage />} /><Route path="/events/:eventId" element={<EventsPage />} />
    <Route path="/system-health" element={<SystemHealthPage />} />
  </Route></Routes></MemoryRouter>);
}

afterEach(() => {
  cleanup();
  vi.unstubAllGlobals();
});

describe("dashboard views", () => {
  it("shows navigation and derives overview counts from the labeled sample lists", async () => {
    mockApi({
      "/api/v1/endpoints": endpoints,
      "/api/v1/events": events,
      "/api/v1/health/live": { status: "alive" },
      "/api/v1/health/ready": { status: "ready", database: "available" },
    });
    renderDashboard("/");

    expect(screen.getByRole("navigation", { name: "Main navigation" })).toBeVisible();
    expect(within(screen.getByRole("navigation", { name: "Main navigation" })).getByRole("link", { name: /Endpoints/ })).toBeVisible();
    expect(await screen.findByText("Process started: powershell.exe")).toBeVisible();
    expect(screen.getByText("SYNTHETIC SAMPLE")).toBeVisible();
    expect(screen.getByText("alive")).toBeVisible();
    expect(screen.getByText("ready")).toBeVisible();
    expect(within(screen.getByText("SAMPLE ENDPOINTS").closest("article")!).getByText("1")).toBeVisible();
    expect(within(screen.getByText("SAMPLE EVENTS").closest("article")!).getByText("1")).toBeVisible();
  });

  it("renders endpoint metadata and supports event detail links", async () => {
    mockApi({ "/api/v1/endpoints": endpoints, "/api/v1/events": events });
    const endpointView = renderDashboard("/endpoints");
    expect(await screen.findByText("lab-windows-01")).toBeVisible();
    expect(screen.getByText("sample-agent-001")).toBeVisible();
    endpointView.unmount();
    renderDashboard("/events/ev-1");
    expect(await screen.findByText("Synthetic detail.")).toBeVisible();
    expect(screen.getByText("ep-1")).toBeVisible();
  });

  it("shows backend readiness failures returned by the health route", async () => {
    mockApi({ "/api/v1/health/live": { status: "alive" }, "/api/v1/health/ready": { status: "not_ready", database: "unavailable" } });
    renderDashboard("/system-health");
    expect(await screen.findByText("alive")).toBeVisible();
    expect(await screen.findByText("not ready")).toBeVisible();
    expect(screen.getByText("Database: unavailable")).toBeVisible();
    expect(screen.getByRole("heading", { name: "Liveness" })).toBeVisible();
    expect(screen.getByRole("heading", { name: "Readiness" })).toBeVisible();
  });

  it("shows a network failure as unavailable without substituting a health result", async () => {
    mockApi({ "/api/v1/health/live": new Error("Network unavailable"), "/api/v1/health/ready": { status: "ready", database: "available" } });
    renderDashboard("/system-health");
    expect(await screen.findByText("Network unavailable")).toBeVisible();
    expect(await screen.findByText("Database: available")).toBeVisible();
  });

  it("shows the empty state for an empty synthetic list", async () => {
    mockApi({ "/api/v1/endpoints": { data_mode: "synthetic", items: [] } });
    renderDashboard("/endpoints");
    expect(await screen.findByRole("status")).toHaveTextContent("No sample endpoints are available.");
  });

  it("reports malformed API data instead of treating it as an empty list", async () => {
    mockApi({ "/api/v1/endpoints": { data_mode: "live", items: [] } });
    renderDashboard("/endpoints");
    expect(await screen.findByRole("alert")).toHaveTextContent("API response format was not recognized");
  });

  it("navigates from the sidebar to the endpoint view", async () => {
    mockApi({ "/api/v1/endpoints": endpoints });
    renderDashboard("/");
    fireEvent.click(within(screen.getByRole("navigation", { name: "Main navigation" })).getByRole("link", { name: /Endpoints/ }));
    await waitFor(() => expect(screen.getByRole("heading", { name: "Endpoints" })).toBeVisible());
  });
});
