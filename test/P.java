package io.github.yadiellorenzo.veyonteacher;
import java.util.*;
/** Exams which are ended soon, and how long the picture stops when Windows shows its secure screen: user, password, port */
public class P {
  static final List<Long> frames = Collections.synchronizedList(new ArrayList<Long>());
  static final Map<Long, String> look = Collections.synchronizedMap(new TreeMap<Long, String>());
  /** size, average color and number of different colors in a grid: a black, an old and a new picture are told apart */
  static String look(Client c) {
    Screen s = c.screen(); long r = 0, g = 0, b = 0, n = 0; Set<Integer> colors = new HashSet<Integer>();
    for (int i = 0; i < s.pixels.length; i += 97) { int x = s.pixels[i]; r += x >> 16 & 255; g += x >> 8 & 255; b += x & 255; n++; colors.add(x); }
    return s.width + "x" + s.height + "/" + r / n + "." + g / n + "." + b / n + "/" + colors.size(); }
  static Client teacher(final String n, String[] a, int interval) throws Exception {
    Client c = new Client("127.0.0.1", Integer.parseInt(a[2]), Login.withPassword(a[0], a[1]), 500, interval, new Client.Listener() {
      public void onConnected(Client c) { } public void onScreen(Client c) { frames.add(System.currentTimeMillis()); } public void onClosed(Client c, boolean d, String x) { log(n + " CLOSED " + d + " " + x); }
      public void onMessage(Client c, UUID f, int m, Map<String, Object> x) { if (f.equals(Features.TOOLBAR)) c.send(Features.TOOLBAR, Features.TOOLBAR_SET_INFO, Features.arguments(false, n, "237", "237-01")); } });
    c.start(); return c; }
  static void log(String s) { System.out.println(s); System.out.flush(); }
  static void step(String s) { log("STEP " + System.currentTimeMillis() + " " + s); }
  static void waitFor(String name) throws Exception { while (!new java.io.File("results/" + name).exists()) Thread.sleep(100); }
  public static void main(String[] a) throws Exception {
    
    Client p = teacher("App", a, 100); Thread.sleep(6000);
    p.setViewer(new Client.Listener() { public void onConnected(Client c) { } public void onScreen(Client c) { long t = System.currentTimeMillis(); frames.add(t); look.put(t, look(c)); } public void onClosed(Client c, boolean d, String x) { } public void onMessage(Client c, UUID f, int m, Map<String, Object> x) { } });
    p.setInterval(40); step("LOCK"); waitFor("locked"); Thread.sleep(9000);
    long lock = Long.parseLong(new String(java.nio.file.Files.readAllBytes(java.nio.file.Paths.get("results/locked"))).trim());
    StringBuilder o = new StringBuilder(); String old = ""; int all = 0, shown = 0;
    for (Map.Entry<Long, String> e : look.entrySet()) { long t = e.getKey() - lock; if (t < -300 || t > 9000) continue; all++; if (t >= -100 && shown++ < 25) o.append(t).append(' ').append(e.getValue()).append(", "); }
    log("RESULT pictures " + all + ": " + o);
    log("DONE"); System.exit(0);
  }
}
