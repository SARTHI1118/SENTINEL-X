export interface HealthResponse {
  status: "alive" | "ready" | "not_ready";
  database?: "available" | "unavailable";
}
