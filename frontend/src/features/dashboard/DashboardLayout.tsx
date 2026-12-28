import { Link, NavLink, Outlet } from "react-router-dom";

const links = [
  ["/", "Overview", "01"],
  ["/analytics", "Security analytics", "02"],
  ["/endpoints", "Endpoints", "03"],
  ["/events", "Events", "04"],
  ["/system-health", "System health", "05"],
] as const;

export function DashboardLayout() {
  return (
    <div className="app-shell">
      <aside className="sidebar">
        <Link className="brand" to="/" aria-label="SENTINEL-X overview">
          <span className="brand-mark" aria-hidden="true">S</span>
          <span>SENTINEL<span className="brand-x">-X</span><small>SECURITY CONSOLE</small></span>
        </Link>
        <p className="nav-label">WORKSPACE</p>
        <nav className="primary-nav" aria-label="Main navigation">
          {links.map(([to, label, number]) => (
            <NavLink key={to} to={to} end={to === "/"}>
              <span className="nav-number">{number}</span>{label}
            </NavLink>
          ))}
        </nav>
        <div className="sidebar-foot"><span className="sample-dot" /> DEVELOPMENT DATA</div>
      </aside>
      <div className="main-column">
        <header className="topbar">
          <span className="topbar-title">Security operations</span>
          <span className="environment-pill"><span className="sample-dot" /> Sample environment</span>
        </header>
        <main className="page-content"><Outlet /></main>
        <footer className="app-footer">SENTINEL-X <span>·</span> Development dashboard <span>·</span> Synthetic endpoint and event samples</footer>
      </div>
    </div>
  );
}
