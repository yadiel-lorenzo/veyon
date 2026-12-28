package io.github.yadiellorenzo.veyonteacher;
import java.util.*;
/** Exams which are ended soon, and how long the picture stops when Windows shows its secure screen: user, password, port */
public class P {
  static final List<Long> frames = Collections.synchronizedList(new ArrayList<Long>());
  static Client teacher(final String n, String[] a, int interval) throws Exception {
    Client c = new Client("127.0.0.1", Integer.parseInt(a[2]), Login.withPassword(a[0], a[1]), 500, interval, new Client.Listener() {
      public void onConnected(Client c) { } public void onScreen(Client c) { frames.add(System.currentTimeMillis()); } public void onClosed(Client c, boolean d, String x) { log(n + " CLOSED " + d + " " + x); }
      public void onMessage(Client c, UUID f, int m, Map<String, Object> x) { if (f.equals(Features.TOOLBAR)) c.send(Features.TOOLBAR, Features.TOOLBAR_SET_INFO, Features.arguments(false, n, "237", "237-01")); } });
    c.start(); return c; }
  static void log(String s) { System.out.println(s); System.out.flush(); }
  static void step(String s) { log("STEP " + System.currentTimeMillis() + " " + s); }
  static void waitFor(String name) throws Exception { while (!new java.io.File("results/" + name).exists()) Thread.sleep(100); }
  public static void main(String[] a) throws Exception {
    Map<String, Object> N = Features.NO_ARGUMENTS, url = Features.arguments("https://example.com", 1);
    Client p = teacher("App", a, 100); Thread.sleep(6000);
    p.send(Features.EXAM, 0, url); Thread.sleep(9000); step("FOLDER"); waitFor("folder"); p.send(Features.EXAM, 1, N); step("END1"); Thread.sleep(30000);
    p.send(Features.EXAM, 0, url); Thread.sleep(1200); p.send(Features.EXAM, 1, N); step("END2"); Thread.sleep(24000);
    p.send(Features.EXAM, 0, url); Thread.sleep(9000); step("KILL"); waitFor("killed"); p.send(Features.EXAM, 1, N); step("END3"); Thread.sleep(30000);
    p.setViewer(new Client.Listener() { public void onConnected(Client c) { } public void onScreen(Client c) { frames.add(System.currentTimeMillis()); } public void onClosed(Client c, boolean d, String x) { } public void onMessage(Client c, UUID f, int m, Map<String, Object> x) { } });
    p.setInterval(40); step("LOCK"); waitFor("locked"); Thread.sleep(9000);
    long lock = Long.parseLong(new String(java.nio.file.Files.readAllBytes(java.nio.file.Paths.get("results/locked"))).trim());
    StringBuilder o = new StringBuilder(); long last = 0, longest = 0; int before = 0, after = 0;
    for (long t : new ArrayList<Long>(frames)) { if (t > lock - 3000 && t < lock) before++; if (t >= lock && t < lock + 8000) { after++; if (t - last > longest) longest = t - last; if (o.length() < 400) o.append(t - lock).append(' '); } last = t; }
    log("RESULT frames in 3 s before " + before + ", in 8 s after the switch " + after + ", longest stop " + longest + " ms, times " + o);
    log("DONE"); System.exit(0);
  }
}
