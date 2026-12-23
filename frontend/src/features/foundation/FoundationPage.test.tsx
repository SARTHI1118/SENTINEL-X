import { render, screen } from "@testing-library/react";
import { describe, expect, it } from "vitest";
import { FoundationPage } from "./FoundationPage";

describe("FoundationPage", () => {
  it("clearly reports that product capabilities are not implemented", () => {
    render(<FoundationPage />);

    expect(screen.getByRole("heading", { name: "Security operations workspace" })).toBeVisible();
    expect(screen.getByRole("status")).toHaveTextContent("foundation only");
  });
});
