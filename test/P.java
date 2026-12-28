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
    p.send(Features.EXAM, 0, Features.arguments("https://en.wikipedia.org/wiki/Moon", 1)); Thread.sleep(14000); step("CLICK"); waitFor("clicked"); p.send(Features.EXAM, 1, Features.NO_ARGUMENTS); Thread.sleep(12000);
    p.setInterval(40); Thread.sleep(3000);
    long cad = System.currentTimeMillis(); step("CAD"); p.keys(0xffe3, 0xffe9, 0xffff); Thread.sleep(7000);
    long esc = System.currentTimeMillis(); step("ESC"); p.keys(0xff1b); Thread.sleep(7000);
    for (long start : new long[]{cad, esc}) { StringBuilder o = new StringBuilder(); int shown = 0; long last = start;
      for (Map.Entry<Long, String> e : look.entrySet()) { long t = e.getKey() - start; if (t < 0 || t > 6900) continue; if (e.getKey() - last > 150 || shown < 12) { if (shown++ < 24) o.append(last - start).append("->").append(t).append(' ').append(e.getValue()).append(", "); } last = e.getKey(); }
      log("RESULT " + (start == cad ? "CAD " : "ESC ") + start + ": " + o); }
    log("DONE"); System.exit(0);
  }
}
