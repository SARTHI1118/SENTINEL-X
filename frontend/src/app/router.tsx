import { createBrowserRouter } from "react-router-dom";
import { DashboardLayout } from "../features/dashboard/DashboardLayout";
import { EndpointsPage } from "../features/dashboard/EndpointsPage";
import { EventsPage } from "../features/dashboard/EventsPage";
import { OverviewPage } from "../features/dashboard/OverviewPage";
import { SystemHealthPage } from "../features/dashboard/SystemHealthPage";

export const appRouter = createBrowserRouter([
  {
    path: "/",
    element: <DashboardLayout />,
    children: [
      { index: true, element: <OverviewPage /> },
      { path: "endpoints", element: <EndpointsPage /> },
      { path: "events", element: <EventsPage /> },
      { path: "events/:eventId", element: <EventsPage /> },
      { path: "system-health", element: <SystemHealthPage /> },
    ],
  },
]);
