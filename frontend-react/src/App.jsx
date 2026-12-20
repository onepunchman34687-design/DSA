import { useEffect, useState } from 'react';
import { api } from './api.js';

export default function App() {
  const [network, setNetwork] = useState(null);
  const [groups, setGroups] = useState([]);
  const [selected, setSelected] = useState('');
  const [other, setOther] = useState('');
  const [friend, setFriend] = useState('');
  const [name, setName] = useState('');
  const [hops, setHops] = useState(2);
  const [friends, setFriends] = useState(null);
  const [reachable, setReachable] = useState(null);
  const [connection, setConnection] = useState(null);
  const [workflow, setWorkflow] = useState('');
  const [exploreMode, setExploreMode] = useState('');
  const [dfsShown, setDfsShown] = useState(false);
  const [notice, setNotice] = useState('');
  const [graphZoom, setGraphZoom] = useState(100);
  const [removeEdge, setRemoveEdge] = useState('');
  const [removePerson, setRemovePerson] = useState('');

  const refresh = async () => {
    const data = await api.social();
    setNetwork(data);
    setGroups((await api.groups()).groups);
  };
  useEffect(() => { refresh().catch(e => setNotice(e.message)); }, []);
  useEffect(() => {
    if (network?.users.length && !network.users.some(u => String(u.id) === selected))
      setSelected(String(network.users[0].id));
  }, [network, selected]);

  const users = network?.users || [];
  const edges = network?.friendships || [];
  const userName = id => users.find(u => u.id === Number(id))?.name || `User ${id}`;
  const graphPoint = (index, count) => {
    const scale = graphZoom / 100;
    const angle = -Math.PI / 2 + (2 * Math.PI * index) / count;
    const radius = Math.max(38, Math.min(164, 62 + count * 13, 151 - 39 * scale));
    return { x: 360 + Math.cos(angle) * radius, y: 155 + Math.sin(angle) * radius };
  };
  const addUser = async e => {
    e.preventDefault();
    try { await api.addUser(name.trim()); setName(''); setNotice('Person added.'); await refresh(); }
    catch (err) { setNotice(err.message); }
  };
  const addFriendship = async e => {
    e.preventDefault();
    try { await api.addFriendship(Number(selected), Number(friend)); setFriend(''); setNotice('Friendship added.'); await refresh(); }
    catch (err) { setNotice(err.message); }
  };
  const showFriends = async () => {
    try { setFriends((await api.friends(selected)).friends); }
    catch (err) { setNotice(err.message); }
  };
  const showReachable = async () => {
    try { setReachable((await api.within(selected, Number(hops))).reachable); }
    catch (err) { setNotice(err.message); }
  };
  const findPath = (start, goal) => {
    const startId = Number(start), goalId = Number(goal);
    if (startId === goalId) return [startId];
    const adj = new Map();
    edges.forEach(e => {
      if (!adj.has(e.from)) adj.set(e.from, []);
      if (!adj.has(e.to)) adj.set(e.to, []);
      adj.get(e.from).push(e.to);
      adj.get(e.to).push(e.from);
    });
    const prev = new Map([[startId, null]]);
    const queue = [startId];
    while (queue.length) {
      const cur = queue.shift();
      for (const next of adj.get(cur) || []) {
        if (prev.has(next)) continue;
        prev.set(next, cur);
        if (next === goalId) {
          const path = [];
          for (let node = next; node !== null; node = prev.get(node)) path.unshift(node);
          return path;
        }
        queue.push(next);
      }
    }
    return null;
  };
  const dfsChains = group => {
    const inGroup = new Set(group);
    const adj = new Map(group.map(id => [id, []]));
    edges.forEach(e => {
      if (!inGroup.has(e.from) || !inGroup.has(e.to)) return;
      adj.get(e.from).push(e.to);
      adj.get(e.to).push(e.from);
    });
    const visited = new Set();
    const chains = [];
    group.forEach(root => {
      if (visited.has(root)) return;
      visited.add(root);
      const children = new Map(group.map(id => [id, []]));
      const stack = [root];
      while (stack.length) {
        const u = stack.pop();
        for (const v of adj.get(u) || []) {
          if (visited.has(v)) continue;
          visited.add(v);
          children.get(u).push(v);
          stack.push(v);
        }
      }
      const walk = (id, chain) => {
        const next = [...chain, id];
        const kids = children.get(id);
        if (!kids.length) { chains.push(next); return; }
        kids.forEach(kid => walk(kid, next));
      };
      walk(root, []);
    });
    return chains;
  };
  const connectedPath = connection?.connected ? findPath(selected, other) : null;
  const changeHops = delta => {
    setHops(h => Math.min(1000, Math.max(0, Number(h || 0) + delta)));
    setReachable(null);
  };
  const checkConnection = async () => {
    try { setConnection(await api.connected(selected, other)); }
    catch (err) { setNotice(err.message); }
  };
  const removeFriendship = async e => {
    e.preventDefault();
    const [a, b] = removeEdge.split('-').map(Number);
    try {
      await api.removeFriendship(a, b);
      setRemoveEdge('');
      setFriends(null); setReachable(null); setConnection(null); setDfsShown(false);
      setNotice('Friendship removed.');
      await refresh();
    } catch (err) { setNotice(err.message); }
  };
  const removeUser = async e => {
    e.preventDefault();
    try {
      await api.removeUser(Number(removePerson));
      setRemovePerson('');
      setFriends(null); setReachable(null); setConnection(null); setDfsShown(false);
      setNotice('Person removed.');
      await refresh();
    } catch (err) { setNotice(err.message); }
  };
  const changeZoom = delta => setGraphZoom(z => Math.min(200, Math.max(50, z + delta)));
  const vertexScale = graphZoom / 100;
  const toggleWorkflow = panel => {
    setWorkflow(workflow === panel ? '' : panel);
    setExploreMode('');
  };

  return <main className="social-app">
    <header className="social-header">
      <div className="eyebrow">FRIENDSPACE</div>
      <h1>Your network</h1>
      <p className="sub">Start with a few people. Add friendships or explore who is connected.</p>
    </header>

    {notice && <div className="social-notice" role="status">{notice}</div>}

    <section className="social-card network-card">
      <div className="network-heading"><div><h2>People and friendships</h2><p>Select a person to use them in the actions below.</p></div><div className="network-tools">{users.length > 0 && <div className="selected-chip"><span>Selected person</span><b>{userName(selected)}</b></div>}<div className="graph-zoom" role="group" aria-label="Node size"><span className="zoom-label">Node size</span><button type="button" className="zoom-btn" onClick={()=>changeZoom(-5)} aria-label="Decrease node size by 5 percent">&minus;5</button><b className="zoom-value">{graphZoom}%</b><button type="button" className="zoom-btn" onClick={()=>changeZoom(5)} aria-label="Increase node size by 5 percent">+5</button></div></div></div>
      {!groups.length && <p>Add people and connect them to start your network.</p>}
      <div className="network-visual">{groups.map((group, gi) => {
        const groupEdges = edges.filter(e => group.includes(e.from) && group.includes(e.to));
        const point = new Map(group.map((id, i) => [id, graphPoint(i, group.length)]));
        return <div className="network-group" key={gi}>
          {groups.length > 1 && <div className="group-label">CONNECTED AREA {gi + 1}</div>}
          <div className="graph-frame"><svg className="friend-graph" viewBox="0 0 720 310" role="img" aria-label={`Network area with ${group.length} people and ${groupEdges.length} friendships`}>
            {groupEdges.map(e => { const a = point.get(e.from), b = point.get(e.to); return <line className="friend-edge" key={`${e.from}-${e.to}`} x1={a.x} y1={a.y} x2={b.x} y2={b.y}><title>{userName(e.from)} and {userName(e.to)} are friends</title></line>; })}
            {group.map(id => { const p = point.get(id); return <g className={'friend-vertex ' + (Number(selected) === id ? 'active' : '')} key={id} role="button" tabIndex="0" aria-label={`Select ${userName(id)}`} onClick={() => setSelected(String(id))} onKeyDown={e => { if (e.key === 'Enter' || e.key === ' ') setSelected(String(id)); }}>
              <circle cx={p.x} cy={p.y} r={22 * vertexScale}/><text className="vertex-id" x={p.x} y={p.y + 4 * vertexScale} style={{ fontSize: `${13 * vertexScale}px` }}>{userName(id).split(' ').map(s => s[0]).join('').slice(0,2)}</text><text className="vertex-name" x={p.x} y={p.y + 39 * vertexScale} style={{ fontSize: `${12 * vertexScale}px` }}>{userName(id)}</text>
            </g>; })}
          </svg></div>
          <details className="edge-details"><summary>Show friendships in this area ({groupEdges.length})</summary><div className="edge-list">{groupEdges.map(e=><span key={`${e.from}-${e.to}`}>{userName(e.from)} - {userName(e.to)}</span>)}</div></details>
        </div>;
      })}</div>
      <div className="graph-legend">
        <span><i className="legend-dot" />Person</span>
        <span><i className="legend-line" />Friendship</span>
        <span className="legend-hint">Click any person in the graph to select them</span>
      </div>
    </section>

    <div className="workflow-actions">
      <button className={workflow === 'grow' ? 'primary active-action' : 'primary'} onClick={() => toggleWorkflow('grow')}>{workflow === 'grow' ? 'Close' : 'Add people or friendships'}</button>
      <button className={workflow === 'explore' ? 'active-action' : ''} onClick={() => toggleWorkflow('explore')}>{workflow === 'explore' ? 'Close' : 'Explore connections'}</button>
    </div>

    {workflow === 'grow' && <section className="workflow-panel">
      <h2>Grow your network</h2>
      <form onSubmit={addUser}><label>New person<input value={name} onChange={e=>setName(e.target.value)} placeholder="Enter a name" maxLength="80" required/></label><button className="primary" type="submit">Add person</button></form>
      <form onSubmit={addFriendship}><label>Person<select value={selected} onChange={e=>setSelected(e.target.value)}>{users.map(u=><option key={u.id} value={u.id}>{u.name}</option>)}</select></label><label>Friend<select value={friend} onChange={e=>setFriend(e.target.value)}><option value="">Choose a person</option>{users.filter(u=>String(u.id)!==selected).map(u=><option key={u.id} value={u.id}>{u.name}</option>)}</select></label><button disabled={!friend} type="submit">Add friendship</button></form>
      <div className="remove-area">
        <h3>Remove from the area</h3>
        <form onSubmit={removeFriendship}><label>Friendship<select value={removeEdge} onChange={e=>setRemoveEdge(e.target.value)}><option value="">Choose a friendship</option>{edges.map(ed=><option key={`${ed.from}-${ed.to}`} value={`${ed.from}-${ed.to}`}>{userName(ed.from)} - {userName(ed.to)}</option>)}</select></label><button className="danger-btn" type="submit" disabled={!removeEdge}>Remove friendship</button></form>
        <form onSubmit={removeUser}><label>Person<select value={removePerson} onChange={e=>setRemovePerson(e.target.value)}><option value="">Choose a person</option>{users.map(u=><option key={u.id} value={u.id}>{u.name}</option>)}</select></label><button className="danger-btn" type="submit" disabled={!removePerson}>Remove person</button></form>
      </div>
    </section>}

    {workflow === 'explore' && <section className="workflow-panel explore-panel">
      <h2>Explore your network</h2>
      <div className="explore-start-row">
        <label className="explore-label">Start with
          <select value={selected} onChange={e=>{setSelected(e.target.value);setFriends(null);setReachable(null);setConnection(null);}}>{users.map(u=><option key={u.id} value={u.id}>{u.name}</option>)}</select>
        </label>
      </div>
      <div className="explore-divider" />
      <div className="explore-options">
        <button className="explore-btn" onClick={()=>{setExploreMode('friends');setFriends(null);setReachable(null);setConnection(null);}}>Direct friends</button>
        <button className="explore-btn" onClick={()=>{setExploreMode('bfs');setReachable(null);setFriends(null);setConnection(null);}}>Find by distance (BFS)</button>
        <button className="explore-btn" onClick={()=>{setExploreMode('connected');setConnection(null);setFriends(null);setReachable(null);}}>Check connection (DFS)</button>
        <button className="explore-btn" onClick={()=>{setExploreMode('dfs');setDfsShown(false);setFriends(null);setReachable(null);setConnection(null);}}>Find connected groups (DFS)</button>
      </div>
      {exploreMode === 'friends' && <div className="explore-result explore-card"><h3>Direct friends of {userName(selected)}</h3><button className="explore-action" onClick={showFriends}>Show friends</button>{friends?.length>0&&<ul className="explore-list">{friends.map(f=><li key={f.id}>{f.name}</li>)}</ul>}{friends?.length===0&&<p className="explore-empty">No direct friends yet.</p>}</div>}
      {exploreMode === 'bfs' && <div className="explore-result explore-card"><h3>People within a number of friendships</h3><label className="explore-label">Maximum steps<span className="step-control"><button type="button" className="step-btn" onClick={()=>changeHops(-5)} aria-label="Decrease maximum steps by 5">&minus;5</button><input type="number" min="0" max="1000" value={hops} onChange={e=>{setHops(e.target.value);setReachable(null);}}/><button type="button" className="step-btn" onClick={()=>changeHops(5)} aria-label="Increase maximum steps by 5">+5</button></span></label><button className="explore-action" onClick={showReachable}>Find people</button>{reachable?.length>0&&<><p className="explore-caption">Reachable from {userName(selected)} within {hops} steps:</p><ul className="explore-list path-list">{reachable.map(u=>{const path=findPath(selected,u.id);const chain=path?path.map(userName):[];return <li key={u.id}><span className="path-name">{u.name}</span><span className="path-steps">{u.distance} step{u.distance===1?'':'s'}</span>{chain.length>0&&<span className="path-chain">{chain.join(' → ')}</span>}</li>;})}</ul></>}{reachable?.length===0&&<p className="explore-empty">No other people found within {hops} steps.</p>}</div>}
      {exploreMode === 'connected' && <div className="explore-result explore-card"><h3>Can two people reach each other?</h3><label className="explore-label">Other person<select value={other} onChange={e=>setOther(e.target.value)}><option value="">Choose a person</option>{users.filter(u=>String(u.id)!==selected).map(u=><option key={u.id} value={u.id}>{u.name}</option>)}</select></label><button className="explore-action" disabled={!other} onClick={checkConnection}>Check</button>{connection&&(connection.connected?<div className="connected"><p>{userName(selected)} and {userName(other)} are connected.</p>{connectedPath&&<p className="connected-steps">How they connect ({connectedPath.length-1} step{connectedPath.length===2?'':'s'}): <span className="path-chain">{connectedPath.map(userName).join(' → ')}</span></p>}</div>:<p className="disconnected">There is no connection between these people.</p>)}</div>}
      {exploreMode === 'dfs' && <div className="explore-result explore-card"><h3>Connected groups</h3><button className="explore-action" onClick={()=>setDfsShown(true)}>Show groups</button>{dfsShown&&<div className="explore-list dfs-groups">{groups.map((group,i)=><ul key={i} className="dfs-group">{dfsChains(group).map((chain,ci)=><li key={ci} className="dfs-chain">{chain.map((id,j)=><span key={id}>{j>0&&<span className="group-arrow" aria-hidden="true"> → </span>}{userName(id)}</span>)}</li>)}</ul>)}</div>}</div>}
    </section>}

    <footer>FriendSpace</footer>
  </main>;
}
