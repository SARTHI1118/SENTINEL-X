import type { ReactNode } from "react";

/** Shared application providers will be composed here as real features are introduced. */
export function AppProviders({ children }: { children: ReactNode }) {
  return children;
}
