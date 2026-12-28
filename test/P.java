package io.github.yadiellorenzo.veyonteacher;
import java.util.*;
/** Three exams which are ended: user, password, port */
public class P {
  static Client teacher(final String n, String[] a, int interval) throws Exception {
    Client c = new Client("127.0.0.1", Integer.parseInt(a[2]), Login.withPassword(a[0], a[1]), 500, interval, new Client.Listener() {
      public void onConnected(Client c) { } public void onScreen(Client c) { } public void onClosed(Client c, boolean d, String x) { log(n + " CLOSED " + d + " " + x); }
      public void onMessage(Client c, UUID f, int m, Map<String, Object> x) { if (f.equals(Features.TOOLBAR)) c.send(Features.TOOLBAR, Features.TOOLBAR_SET_INFO, Features.arguments(true, n, "237", "237-01")); } });
    c.start(); return c; }
  static void log(String s) { System.out.println(s); System.out.flush(); }
  static void step(String s) { log("STEP " + System.currentTimeMillis() + " " + s); }
  static void waitFor(String name) throws Exception { while (!new java.io.File("results/" + name).exists()) Thread.sleep(100); }
  public static void main(String[] a) throws Exception {
    Client p = teacher("App", a, 500); Thread.sleep(6000);
    Map<String, Object> url = Features.arguments("https://en.wikipedia.org/wiki/Moon", 1); Map<String, Object> N = Features.NO_ARGUMENTS;
    Thread.sleep(4000); step("START"); Thread.sleep(2000);
    p.send(Features.EXAM, 0, url); Thread.sleep(14000); step("CLICK"); waitFor("clicked"); p.send(Features.EXAM, 1, N); step("END1"); Thread.sleep(27000);
    p.send(Features.EXAM, 0, url); Thread.sleep(1200); p.send(Features.EXAM, 1, N); step("END2"); Thread.sleep(27000);
    p.send(Features.EXAM, 0, url); Thread.sleep(6000); p.send(Features.EXAM, 1, N); step("END3"); Thread.sleep(27000);
    if (a.length > 3) { p.send(UUID.fromString("e2b6d04c-79f1-4c35-8a0e-d51c3f9b7a28"), 6, N); step("RESTART"); Thread.sleep(3000); }
    log("DONE"); System.exit(0);
  }
}
