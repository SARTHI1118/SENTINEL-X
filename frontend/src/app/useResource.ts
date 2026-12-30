import { useEffect, useState } from "react";

export type Resource<T> =
  | { state: "loading" }
  | { state: "error"; message: string }
  | { state: "ready"; value: T };

export function useResource<T>(load: (signal: AbortSignal) => Promise<T>): Resource<T> {
  const [resource, setResource] = useState<Resource<T>>({ state: "loading" });

  useEffect(() => {
    const controller = new AbortController();
    setResource({ state: "loading" });
    load(controller.signal).then(
      (value) => {
        if (!controller.signal.aborted) {
          setResource({ state: "ready", value });
        }
      },
      (error: unknown) => {
        if (!controller.signal.aborted) {
          setResource({ state: "error", message: error instanceof Error ? error.message : "Request failed" });
        }
      },
    );
    return () => controller.abort();
  }, [load]);

  return resource;
}
