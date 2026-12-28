import type { CountMetric } from "../../types/api";
import { Link } from "react-router-dom";

export function DistributionChart({
  title,
  rows,
  emptyMessage,
  linkFor,
}: {
  title: string;
  rows: CountMetric[];
  emptyMessage: string;
  linkFor: (row: CountMetric) => string;
}) {
  return <section className="analytics-card" aria-label={title}>
    <h2>{title}</h2>
    {rows.length === 0 ? <p className="analytics-empty" role="status">{emptyMessage}</p> :
      <ul className="distribution-list">{rows.map((row) => <li key={row.key}>
        <Link to={linkFor(row)} aria-label={`${row.label}: ${row.count} ${row.count === 1 ? "event" : "events"}, ${row.percentage.toFixed(2)} percent`}>
          <span className="distribution-label">{row.label}</span>
          <span className="distribution-value">{row.count} · {row.percentage.toFixed(2)}%</span>
          <span className="distribution-track" aria-hidden="true"><span style={{ width: `${row.percentage}%` }} /></span>
        </Link>
      </li>)}</ul>}
  </section>;
}

export function ActivityChart({
  points,
  interval,
}: {
  points: { timestamp: string; count: number }[];
  interval: string;
}) {
  if (points.length === 0) return <section className="analytics-card"><h2>Event activity over time</h2><p className="analytics-empty" role="status">No timestamped events match these filters.</p></section>;
  const times = points.map((point) => new Date(point.timestamp).getTime());
  const valid = points.filter((_, index) => Number.isFinite(times[index]));
  const validTimes = times.filter(Number.isFinite);
  if (valid.length === 0) return <section className="analytics-card"><h2>Event activity over time</h2><p className="analytics-empty" role="status">No valid event timestamps are available for the chart.</p></section>;
  const min = Math.min(...validTimes);
  const max = Math.max(...validTimes);
  const maxCount = Math.max(...valid.map((point) => point.count), 1);
  const coordinates = valid.map((point) => {
    const time = new Date(point.timestamp).getTime();
    const x = max === min ? 350 : 34 + ((time - min) / (max - min)) * 632;
    const y = 174 - (point.count / maxCount) * 140;
    return { point, x, y };
  });
  return <section className="analytics-card"><h2>Event activity over time</h2>
    <p className="chart-subtitle">Observed buckets only · {interval} · UTC</p>
    <svg className="activity-chart" viewBox="0 0 700 220" role="img" aria-label={`Event activity over time in ${interval} buckets`}>
      <title>Event activity by timestamp</title>
      <desc>Each point is a non-empty time bucket. No missing intervals are filled.</desc>
      {[34, 104, 174].map((y) => <line key={y} x1="34" x2="666" y1={y} y2={y} className="chart-gridline" />)}
      {coordinates.length > 1 && <polyline points={coordinates.map(({ x, y }) => `${x},${y}`).join(" ")} className="activity-line" />}
      {coordinates.map(({ point, x, y }) => <g key={point.timestamp}>
        <circle cx={x} cy={y} r="5" className="activity-point"><title>{new Intl.DateTimeFormat("en", { dateStyle: "medium", timeStyle: "short", timeZone: "UTC" }).format(new Date(point.timestamp))}: {point.count} events</title></circle>
        <text x={x} y="199" textAnchor="middle" className="chart-axis-label">{new Intl.DateTimeFormat("en", { month: "short", day: "numeric", hour: "2-digit", minute: "2-digit", timeZone: "UTC" }).format(new Date(point.timestamp))}</text>
      </g>)}
    </svg>
  </section>;
}
