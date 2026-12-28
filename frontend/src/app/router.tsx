import { createBrowserRouter } from "react-router-dom";
import { DashboardLayout } from "../features/dashboard/DashboardLayout";
import { EndpointsPage } from "../features/dashboard/EndpointsPage";
import { EventsPage } from "../features/dashboard/EventsPage";
import { OverviewPage } from "../features/dashboard/OverviewPage";
import { SystemHealthPage } from "../features/dashboard/SystemHealthPage";
import { SecurityAnalyticsPage } from "../features/dashboard/SecurityAnalyticsPage";

export const appRouter = createBrowserRouter([
  {
    path: "/",
    element: <DashboardLayout />,
    children: [
      { index: true, element: <OverviewPage /> },
      { path: "analytics", element: <SecurityAnalyticsPage /> },
      { path: "endpoints", element: <EndpointsPage /> },
      { path: "endpoints/:endpointId", element: <EndpointsPage /> },
      { path: "events", element: <EventsPage /> },
      { path: "events/:eventId", element: <EventsPage /> },
      { path: "system-health", element: <SystemHealthPage /> },
    ],
  },
]);
