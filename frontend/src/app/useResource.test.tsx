import { act, renderHook, waitFor } from "@testing-library/react";
import { describe, expect, it } from "vitest";
import { useResource } from "./useResource";

describe("useResource", () => {
  it("ignores a response that arrives after its request was aborted", async () => {
    let resolveFirst: ((value: string) => void) | undefined;
    const firstLoad = () => new Promise<string>((resolve) => {
      resolveFirst = resolve;
    });
    const secondLoad = () => Promise.resolve("new response");
    const { result, rerender } = renderHook(({ load }) => useResource(load), {
      initialProps: { load: firstLoad },
    });
    rerender({ load: secondLoad });
    await waitFor(() => expect(result.current).toEqual({ state: "ready", value: "new response" }));

    await act(async () => {
      resolveFirst?.("stale response");
    });

    expect(result.current).toEqual({ state: "ready", value: "new response" });
  });
});
