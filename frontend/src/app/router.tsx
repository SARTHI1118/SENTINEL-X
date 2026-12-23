import { createBrowserRouter } from "react-router-dom";
import { FoundationPage } from "../features/foundation/FoundationPage";

export const appRouter = createBrowserRouter([
  {
    path: "/",
    element: <FoundationPage />,
  },
]);
