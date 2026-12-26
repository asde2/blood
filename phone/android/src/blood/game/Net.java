package blood.game;

import java.io.*;
import java.net.*;
import java.util.*;

/** The same talk between computers as net/wire.c, so a phone and a PC play together. */
public class Net {
    static final int MOST_PEERS = 32, MOST_MESSAGE = 1 << 20, MOST_WAITING = 8 << 20;

    private static class Event {
        final int kind, from;
        final byte[] data;
        Event(int kind, int from, byte[] data) { this.kind = kind; this.from = from; this.data = data; }
    }

    private class Peer {
        final int number;
        Socket s;
        boolean told, closed;
        final ArrayDeque<byte[]> out = new ArrayDeque<byte[]>();
        int waiting;
        Peer(int number, Socket s) { this.number = number; this.s = s; }

        void run(final String host, final int port) {
            new Thread() { public void run() {
                try {
                    if (host != null) {
                        s.connect(new InetSocketAddress(InetAddress.getByName(host), port), 15000);
                    }
                    s.setTcpNoDelay(true);
                    synchronized (Net.this) {
                        if (closed) return;
                        told = true;
                        tell(1, number, NONE);
                    }
                    new Thread() { public void run() { write(); } }.start();
                    read();
                } catch (IOException e) { drop(Peer.this, true); }
            } }.start();
        }

        void read() throws IOException {
            DataInputStream in = new DataInputStream(new BufferedInputStream(s.getInputStream(), 65536));
            for (;;) {
                int n = Integer.reverseBytes(in.readInt());
                if (n < 0 || n > MOST_MESSAGE) throw new IOException();
                byte[] b = new byte[n];
                in.readFully(b);
                synchronized (Net.this) {
                    if (closed) return;
                    tell(3, number, b);
                }
            }
        }

        void write() {
            try {
                OutputStream o = s.getOutputStream();
                for (;;) {
                    byte[] b;
                    synchronized (Net.this) {
                        while (out.isEmpty()) {
                            if (closed) { s.close(); return; }
                            Net.this.wait();
                        }
                        b = out.poll();
                    }
                    o.write(b);
                    synchronized (Net.this) { waiting -= b.length; }
                }
            } catch (IOException e) { drop(this, true);
            } catch (InterruptedException e) { drop(this, true); }
        }
    }

    private static final byte[] NONE = new byte[0];
    private final Peer[] peers = new Peer[MOST_PEERS];
    private final ArrayDeque<Event> events = new ArrayDeque<Event>();
    private ServerSocket listener;
    private DatagramSocket ear;
    private String title = "";

    private void tell(int kind, int from, byte[] data) { events.add(new Event(kind, from, data)); }

    private synchronized void drop(Peer p, boolean say) {
        if (p.closed) return;
        p.closed = true;
        peers[p.number - 1] = null;
        if (say) tell(p.told ? 2 : 4, p.number, NONE);
        // What waits is still sent when the game itself has said goodbye.
        if (say || !p.told || p.out.isEmpty()) try { p.s.close(); } catch (IOException e) { }
        notifyAll();
    }

    private Peer add(Socket s) {
        for (int k = 0; k < MOST_PEERS; k++) if (peers[k] == null) return peers[k] = new Peer(k + 1, s);
        try { s.close(); } catch (IOException e) { }
        return null;
    }

    public synchronized void close() {
        for (Peer p : peers.clone()) if (p != null) drop(p, false);
        try { if (listener != null) listener.close(); } catch (IOException e) { }
        listener = null;
        if (ear != null) ear.close();
        ear = null;
        title = "";
        events.clear();
    }

    public synchronized int host(int port) {
        close();
        final ServerSocket l;
        try {
            l = new ServerSocket();
            l.setReuseAddress(true);
            l.bind(new InetSocketAddress(port), 16);
        } catch (IOException e) { return 98; }
        listener = l;
        listen(port);
        new Thread() { public void run() {
            for (;;) {
                try {
                    Socket s = l.accept();
                    Peer p;
                    synchronized (Net.this) { p = listener == l ? add(s) : null; }
                    if (p != null) p.run(null, 0);
                } catch (IOException e) { return; }
            }
        } }.start();
        return 0;
    }

    public synchronized int join(String host, int port) {
        close();
        if (host.length() == 0 || host.length() > 250 || port < 1 || port > 65535) return 2;
        add(new Socket()).run(host, port);
        return 0;
    }

    /** Hears questions and answers of the local network. */
    private void listen(int port) {
        if (ear != null) return;
        final DatagramSocket d;
        try {
            d = new DatagramSocket(null);
            d.setBroadcast(true);
            if (port != 0) d.setReuseAddress(true);
            d.bind(new InetSocketAddress(port));
        } catch (IOException e) { return; }
        ear = d;
        new Thread() { public void run() {
            byte[] b = new byte[400];
            for (;;) {
                try {
                    DatagramPacket p = new DatagramPacket(b, b.length);
                    d.receive(p);
                    String text = new String(b, 0, p.getLength(), "UTF-8"), answer = null;
                    synchronized (Net.this) {
                        if (ear != d) return;
                        if (text.equals("blood?")) {
                            if (listener != null && title.length() > 0) answer = "blood!" + title;
                        } else if (text.startsWith("blood!") && listener == null) {
                            tell(5, 0, (p.getAddress().getHostAddress() + "\n" + text.substring(6)).getBytes("UTF-8"));
                        }
                    }
                    if (answer != null) {
                        byte[] a = answer.getBytes("UTF-8");
                        d.send(new DatagramPacket(a, a.length, p.getSocketAddress()));
                    }
                } catch (IOException e) { if (d.isClosed()) return; }
            }
        } }.start();
    }

    public synchronized void look(final int port) {
        listen(0);
        final DatagramSocket d = ear;
        if (d == null) return;
        // Android lets no sending happen on the thread of the screen, and a page has its own, but one never knows.
        new Thread() { public void run() {
            byte[] q = { 'b', 'l', 'o', 'o', 'd', '?' };
            for (String to : new String[] { "255.255.255.255", "127.0.0.1" }) {
                try { d.send(new DatagramPacket(q, q.length, InetAddress.getByName(to), port)); } catch (IOException e) { }
            }
        } }.start();
    }

    public synchronized void title(String text) { title = text.length() > 90 ? text.substring(0, 90) : text; }

    /** Everything that has happened, one in a line: "kind from bytes-in-base64". */
    public synchronized String poll() {
        StringBuilder out = new StringBuilder();
        while (!events.isEmpty() && out.length() < 1 << 20) {
            Event e = events.poll();
            if (out.length() > 0) out.append('\n');
            out.append(e.kind).append(' ').append(e.from).append(' ').append(pack(e.data));
        }
        return out.toString();
    }

    public synchronized int send(int to, String text) {
        Peer p = to < 1 || to > MOST_PEERS ? null : peers[to - 1];
        if (p == null) return -1;
        byte[] data = unpack(text);
        if (data.length > MOST_MESSAGE) return -1;
        if (p.waiting + data.length + 4 > MOST_WAITING) { drop(p, true); return -1; }
        byte[] b = new byte[data.length + 4];
        for (int k = 0; k < 4; k++) b[k] = (byte) (data.length >> (8 * k));
        System.arraycopy(data, 0, b, 4, data.length);
        p.out.add(b);
        p.waiting += b.length;
        notifyAll();
        return p.waiting;
    }

    public synchronized void kick(int to) { if (to > 0 && to <= MOST_PEERS && peers[to - 1] != null) drop(peers[to - 1], false); }

    public String address() {
        StringBuilder out = new StringBuilder();
        try {
            for (NetworkInterface i : Collections.list(NetworkInterface.getNetworkInterfaces())) {
                if (!i.isUp() || i.isLoopback()) continue;
                for (InetAddress a : Collections.list(i.getInetAddresses())) {
                    if (!(a instanceof Inet4Address) || a.isLinkLocalAddress()) continue;
                    // Wi-Fi goes first: a mobile network has addresses nobody nearby can reach.
                    String one = a.getHostAddress() + "\n";
                    if (i.getName().startsWith("wlan") || i.getName().startsWith("ap")) out.insert(0, one); else out.append(one);
                }
            }
        } catch (SocketException e) { }
        return out.toString().trim();
    }

    private static final String LETTERS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    static String pack(byte[] b) {
        StringBuilder o = new StringBuilder(b.length * 4 / 3 + 4);
        for (int k = 0; k < b.length; k += 3) {
            int left = b.length - k;
            int v = (b[k] & 255) << 16 | (left > 1 ? (b[k + 1] & 255) << 8 : 0) | (left > 2 ? b[k + 2] & 255 : 0);
            o.append(LETTERS.charAt(v >> 18)).append(LETTERS.charAt(v >> 12 & 63));
            o.append(left > 1 ? LETTERS.charAt(v >> 6 & 63) : '=').append(left > 2 ? LETTERS.charAt(v & 63) : '=');
        }
        return o.toString();
    }

    private static final byte[] VALUES = new byte[128];
    static { for (int k = 0; k < 64; k++) VALUES[LETTERS.charAt(k)] = (byte) k; }

    static byte[] unpack(String s) {
        int n = s.length(), end = n * 3 / 4;
        while (n > 0 && s.charAt(n - 1) == '=') { n--; end--; }
        byte[] o = new byte[end];
        int v = 0, have = 0, at = 0;
        for (int k = 0; k < n; k++) {
            v = v << 6 | VALUES[s.charAt(k) & 127];
            have += 6;
            if (have >= 8) { have -= 8; o[at++] = (byte) (v >> have); }
        }
        return o;
    }
}
