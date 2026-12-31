// Le témoin et le décompte (host/RecordingIndicator.cs), hors du jeu : une image de chaque état, dans le dossier donné.
using System;
using System.Drawing;
static class Essai
{
    [STAThread] static void Main(string[] a)
    {
        string nom = ""; int n = 0;
        Temoin.Essai = b => { b.Save(a[0] + "\\" + nom + n + ".png"); n++; };
        int h = int.Parse(a[1]);
        if (a.Length > 2) Dits.Mettre(new System.Collections.Generic.Dictionary<string, object> { { "Arrêter", "Beenden" }, { "Refaire", "Neu aufnehmen" }, { "Maintenir", "Halten" }, { "Lancer", "Starten" }, { "Menu", "Menü" }, { "Le clip se met en place", "Der Clip wird vorbereitet" }, { "Prépare-toi", "Mach dich bereit" } });  // en allemand
        var z = new Win.RECT { l = 0, t = 0, r = h * 16 / 9, b = h };
        Action<string, Temoin.Etat, int, double, int> un = (q, e, c, f, attendre) => { nom = q; n = 0; using (var t = new Temoin()) { t.Dire(() => z, e, c, f); var x = DateTime.Now; while ((DateTime.Now - x).TotalMilliseconds < attendre) { System.Windows.Forms.Application.DoEvents(); System.Threading.Thread.Sleep(5); } t.Arreter(); } };
        un("installe", Temoin.Etat.Installe, 0, 0, 500); un("prepare", Temoin.Etat.Prepare, 0, 0, 50);
        for (int c = 3; c > 0; c--) un("compte" + c + "_", Temoin.Etat.Compte, c, 0, 700);
        un("piste", Temoin.Etat.Piste, 0, 44, 1200); un("clip", Temoin.Etat.Clip, 0, 0, 600);
    }
}
