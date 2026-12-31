// Ce que ViceCut écrit par-dessus le jeu pendant un enregistrement : le témoin (point rouge et temps écoulé), et, pour ajouter une piste,
// le bandeau « Prépare-toi » puis le décompte, celui d'une amorce de film.
//
// Une fenêtre en calque, transparente au point près, qui ne prend jamais le clavier ni la souris et n'est pas dans l'image du jeu
// (donc pas dans les vidéos). Les mesures sont pour une image de 1080 lignes, et suivent la taille du jeu.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Drawing.Text;
using System.Runtime.InteropServices;
using System.Windows.Forms;

/// Ce que le programme écrit lui-même, dans la langue choisie : la page lui donne les phrases (ui/languages.js, DITS_HOTE).
static class Dits
{
    static volatile Dictionary<string, string> mots = new Dictionary<string, string>();
    public static void Mettre(Dictionary<string, object> d)
    {
        var n = new Dictionary<string, string>();
        if (d != null) foreach (var x in d) n[x.Key] = x.Value as string;
        mots = n;
    }
    public static string Dire(string s) { string t; return mots.TryGetValue(s, out t) && !string.IsNullOrEmpty(t) ? t : s; }
}

sealed class Temoin : Form
{
    public enum Etat { Rien, Clip, Installe, Prepare, Compte, Piste }

    const string Titre = "Bahnschrift Condensed";  // les titres étroits des menus du jeu
    static readonly Color Fond = Color.FromArgb(240, 30, 30, 41), Encre = Color.FromArgb(21, 21, 28), Filet = Color.FromArgb(255, 58, 57, 72);
    static readonly Color Blanc = Color.FromArgb(244, 244, 246), Gris = Color.FromArgb(176, 174, 190), Rose = Color.FromArgb(255, 141, 183), Rouge = Color.FromArgb(240, 62, 54);

    readonly System.Windows.Forms.Timer horloge = new System.Windows.Forms.Timer { Interval = 250 };
    readonly Stopwatch temps = new Stopwatch();
    Func<Win.RECT> zone;
    Etat etat;
    int chiffre;
    double fin;    // la durée de ce qui est encore à jouer du clip, en secondes ; 0 : inconnue
    long avance;   // millisecondes déjà enregistrées quand le témoin apparaît (page rechargée en route)
    string pareil; // ce qui est déjà à l'écran : on ne repeint que ce qui change

    public Temoin()
    {
        FormBorderStyle = FormBorderStyle.None; ShowInTaskbar = false; StartPosition = FormStartPosition.Manual; TopMost = true;
        horloge.Tick += delegate { Peindre(); };
    }
    protected override bool ShowWithoutActivation { get { return true; } }
    protected override CreateParams CreateParams
    {
        get { var c = base.CreateParams; c.ExStyle |= 0x08000000 | 0x80 | 0x20 | 0x8 | 0x80000; return c; }  // sans activer, outil, traversable, dessus, calque
    }

    TimeSpan Ecoule { get { return temps.Elapsed + TimeSpan.FromMilliseconds(avance); } }
    public void Commencer(Func<Win.RECT> z, long deja) { Montrer(z, Etat.Clip, 0, 0, deja); }
    public void Dire(Func<Win.RECT> z, Etat e, int n = 0, double duree = 0) { Montrer(z, e, n, duree, 0); }
    void Montrer(Func<Win.RECT> z, Etat e, int n, double duree, long deja)
    {
        zone = z; etat = e; chiffre = n; fin = duree; avance = deja; pareil = null;
        temps.Restart();
        horloge.Interval = e == Etat.Compte ? 15 : e == Etat.Installe ? 30 : 100;
        Peindre(); Show(); horloge.Start();
    }
    public void Arreter() { horloge.Stop(); temps.Stop(); etat = Etat.Rien; Hide(); }

    // ---------------------------------------------------------------- le dessin
    float u;       // un point d'une image de 1080 lignes
    Font F(string famille, float taille, FontStyle s = FontStyle.Regular) { return new Font(famille, taille * u, s, GraphicsUnit.Pixel); }
    static readonly StringFormat Juste = new StringFormat(StringFormat.GenericTypographic) { FormatFlags = StringFormatFlags.NoWrap | StringFormatFlags.MeasureTrailingSpaces };

    /// Un morceau du bandeau : ce qu'il prend en largeur, et comment il se dessine à partir de X.
    struct Bout { public float Large; public Action<Graphics, float> Peint; }
    static float Largeur(string t, Font f) { using (var b = new Bitmap(1, 1)) using (var g = Graphics.FromImage(b)) { g.TextRenderingHint = TextRenderingHint.AntiAlias; return g.MeasureString(t, f, 10000, Juste).Width; } }
    /// Un texte, son milieu à hauteur Y.
    void Ecrire(Graphics g, string t, Font f, Color c, float x, float y)
    {
        var a = f.FontFamily;  // centré sur la hauteur des chiffres et des capitales, pas sur la ligne
        float em = a.GetEmHeight(f.Style), haut = a.GetCellAscent(f.Style) / em * f.Size;
        using (var p = new SolidBrush(c)) g.DrawString(t, f, p, x, y - haut + f.Size * 0.355f, Juste);
    }
    Bout Texte(string t, string famille, float taille, FontStyle s, Color c)
    {
        var f = F(famille, taille, s);
        return new Bout { Large = Largeur(t, f), Peint = (g, x) => { Ecrire(g, t, f, c, x, haute / 2); f.Dispose(); } };
    }
    Bout Vide(float l) { return new Bout { Large = l * u, Peint = delegate { } }; }
    Bout Trait() { return new Bout { Large = Math.Max(1, u), Peint = (g, x) => { using (var p = new SolidBrush(Filet)) g.FillRectangle(p, (float)Math.Round(x), 0, Math.Max(1, (float)Math.Round(u)), haute); } }; }
    const string Gauche = "◄", Droite = "►";  // les flèches de la croix, dessinées et non écrites
    /// Une touche du clavier, ou une flèche de la manette.
    Bout Touche(string t)
    {
        bool fleche = t == Gauche || t == Droite;
        float cote = 28 * u, l = cote;
        Font f = fleche ? null : F(Titre, 14, FontStyle.Bold);
        if (!fleche) l = Math.Max(cote, Largeur(t, f) + 16 * u);
        return new Bout
        {
            Large = l,
            Peint = (g, x) =>
            {
                float y = (haute - cote) / 2;
                using (var c = Arrondi(new RectangleF(x, y, l, cote), 4 * u)) using (var p = new SolidBrush(Blanc)) g.FillPath(p, c);
                if (!fleche) { Ecrire(g, t, f, Encre, x + (l - Largeur(t, f)) / 2, haute / 2); f.Dispose(); return; }
                Fleche(g, x + l / 2, haute / 2, 13 * u, t == Droite ? -1 : 1);
            }
        };
    }
    static GraphicsPath Arrondi(RectangleF r, float k)
    {
        var c = new GraphicsPath();
        c.AddArc(r.X, r.Y, 2 * k, 2 * k, 180, 90); c.AddArc(r.Right - 2 * k, r.Y, 2 * k, 2 * k, 270, 90);
        c.AddArc(r.Right - 2 * k, r.Bottom - 2 * k, 2 * k, 2 * k, 0, 90); c.AddArc(r.X, r.Bottom - 2 * k, 2 * k, 2 * k, 90, 90); c.CloseFigure();
        return c;
    }
    /// Une flèche de la croix, telle qu'elle est gravée sur la DualSense. H : sa hauteur ; S : 1 à gauche, -1 à droite.
    static void Fleche(Graphics g, float x, float y, float h, int s)
    {
        using (var p = new SolidBrush(Encre)) g.FillPolygon(p, new[] { new PointF(x - s * h * 0.45f, y), new PointF(x + s * h * 0.35f, y - h / 2), new PointF(x + s * h * 0.35f, y + h / 2) });
    }
    Bout Pastille(bool allume)
    {
        float d = 12 * u;
        return new Bout { Large = d, Peint = (g, x) => { using (var p = new SolidBrush(allume ? Rouge : Color.FromArgb(120, 42, 39))) g.FillEllipse(p, x, (haute - d) / 2, d, d); } };
    }
    /// « [F8] [R1][►] faire ceci » ; TENIR : en gardant le bouton appuyé ; MENU : le geste du menu.
    IEnumerable<Bout> Geste(string quoi, bool tenir, bool menu = false)
    {
        yield return Vide(18);
        yield return Trait();
        yield return Vide(18);
        if (tenir) { yield return Texte(Dits.Dire("Maintenir"), Titre, 18, FontStyle.Bold, Gris); yield return Vide(9); }
        yield return Touche(menu ? "F12" : "F8"); yield return Vide(11); yield return Touche("R1"); yield return Vide(3); yield return Touche(menu ? Gauche : Droite); yield return Vide(10);
        yield return Texte(Dits.Dire(quoi), Titre, 18, FontStyle.Bold, Blanc);
    }

    float haute;  // du bandeau
    /// Ce que dit le bandeau maintenant.
    List<Bout> Contenu()
    {
        var l = new List<Bout>();
        bool rec = etat == Etat.Clip || etat == Etat.Piste;
        if (rec)
        {
            var t = Ecoule;
            l.Add(Vide(16)); l.Add(Pastille(temps.ElapsedMilliseconds / 500 % 2 == 0)); l.Add(Vide(11));
            // Chaque chiffre a la même largeur : le bandeau ne bouge pas quand le temps passe.
            foreach (char c in Duree(t.TotalSeconds)) l.Add(Chiffre(c, Blanc));
            if (fin > 0) { l.Add(Vide(8)); foreach (char c in Duree(fin)) l.Add(Chiffre(c, Gris)); }
            if (etat == Etat.Piste && temps.ElapsedMilliseconds < 5000) { l.AddRange(Geste("Arrêter", false)); l.AddRange(Geste("Refaire", true)); }
            l.Add(Vide(18));
            return l;
        }
        l.Add(Vide(22));
        l.Add(Texte(Dits.Dire(etat == Etat.Installe ? "Le clip se met en place" : "Prépare-toi"), Titre, 26, FontStyle.Bold, Blanc));
        l.Add(Vide(4));
        if (etat == Etat.Prepare) l.AddRange(Geste("Lancer", false));
        l.AddRange(Geste("Menu", false, true));  // de quoi faire apparaître et préparer un véhicule ; « Annuler » y est aussi
        l.Add(Vide(22));
        return l;
    }
    static string Duree(double s) { int n = (int)s; return (n >= 3600 ? n / 3600 + ":" : "") + (n / 60 % 60).ToString("00") + ":" + (n % 60).ToString("00"); }
    Bout Chiffre(char c, Color teinte)
    {
        var f = F(Titre, 23, FontStyle.Bold);
        float l = c == ':' ? 6 * u : 11 * u, x0 = (l - Largeur(c.ToString(), f)) / 2;
        return new Bout { Large = l, Peint = (g, x) => { Ecrire(g, c.ToString(), f, teinte, x + x0, haute / 2); f.Dispose(); } };
    }

    void Peindre()
    {
        if (etat == Etat.Rien) return;
        var z = zone();
        int lz = z.r - z.l, hz = z.b - z.t;
        if (lz < 64 || hz < 64) return;
        u = Math.Max(0.7f, hz / 1080f);
        if (etat == Etat.Compte) { Amorce(z); return; }
        bool rec = etat == Etat.Clip || etat == Etat.Piste;
        haute = (float)Math.Round((rec ? 42 : 58) * u);
        string dit = etat + "|" + lz + "x" + hz + "|" + z.l + "," + z.t + "|" + (rec ? temps.ElapsedMilliseconds / 500 + (temps.ElapsedMilliseconds < 5000 ? "+" : "") : etat == Etat.Installe ? temps.ElapsedMilliseconds.ToString() : "");
        if (dit == pareil) return;
        pareil = dit;
        var bouts = Contenu();
        float large = 0;
        foreach (var b in bouts) large += b.Large;
        int l = (int)Math.Ceiling(large), h = (int)haute;
        using (var image = new Bitmap(l, h, PixelFormat.Format32bppPArgb))
        {
            using (var g = Graphics.FromImage(image))
            {
                g.SmoothingMode = SmoothingMode.AntiAlias; g.TextRenderingHint = TextRenderingHint.AntiAlias; g.PixelOffsetMode = PixelOffsetMode.HighQuality;
                g.Clear(Color.Transparent);
                using (var p = new SolidBrush(Fond)) g.FillRectangle(p, 0, 0, l, h);
                float x = 0, ligne = (float)Math.Round(3 * u);
                foreach (var b in bouts) { b.Peint(g, x); x += b.Large; }
                // En bas, un trait : le clip qui se met en place, puis où l'on en est du clip.
                using (var p = new SolidBrush(Rose))
                {
                    if (etat == Etat.Prepare) g.FillRectangle(p, 0, h - ligne, l, ligne);
                    if (etat == Etat.Installe) { double k = temps.Elapsed.TotalSeconds / 1.4 % 1, m = 0.5 - 0.5 * Math.Cos(k * 2 * Math.PI); g.FillRectangle(p, (float)(m * l * 0.75), h - ligne, l * 0.25f, ligne); }
                    if (etat == Etat.Piste && fin > 0) g.FillRectangle(p, 0, h - ligne, (float)(l * Math.Min(1, Ecoule.TotalSeconds / fin)), ligne);
                }
            }
            Afficher(image, z.l + (lz - l) / 2, z.t + (int)(24 * u));
        }
    }

    /// Le décompte, comme l'amorce d'un film : un chiffre dans une cible, et une aiguille qui en fait le tour à chaque seconde.
    void Amorce(Win.RECT z)
    {
        int c = (int)Math.Round(300 * u), bas = (int)Math.Round(58 * u), l = c + (int)Math.Round(120 * u);
        float k = (float)Math.Min(1, temps.Elapsed.TotalSeconds), m = l / 2f, y = c / 2f, r = c / 2f - 3 * u;
        haute = (float)Math.Round(44 * u);
        using (var image = new Bitmap(l, c + bas, PixelFormat.Format32bppPArgb))
        {
            using (var g = Graphics.FromImage(image))
            {
                g.SmoothingMode = SmoothingMode.AntiAlias; g.TextRenderingHint = TextRenderingHint.AntiAlias; g.PixelOffsetMode = PixelOffsetMode.HighQuality;
                g.Clear(Color.Transparent);
                var rond = new RectangleF(m - r, y - r, 2 * r, 2 * r);
                using (var p = new SolidBrush(Color.FromArgb(160, 30, 24, 46))) g.FillEllipse(p, rond);
                using (var p = new SolidBrush(Color.FromArgb(130, 255, 141, 183))) if (k > 0.002f) g.FillPie(p, rond.X, rond.Y, rond.Width, rond.Height, -90, 360 * k);
                using (var t = new Pen(Color.FromArgb(120, 255, 255, 255), Math.Max(1, 1.5f * u))) { g.DrawLine(t, m - r, y, m + r, y); g.DrawLine(t, m, y - r, m, y + r); }
                using (var t = new Pen(Color.FromArgb(235, 255, 255, 255), 3 * u)) { g.DrawEllipse(t, rond); float i = r * 0.84f; g.DrawEllipse(t, m - i, y - i, 2 * i, 2 * i); }
                double a = (k * 360 - 90) * Math.PI / 180;
                using (var t = new Pen(Color.White, 3.5f * u)) g.DrawLine(t, m, y, m + (float)Math.Cos(a) * r, y + (float)Math.Sin(a) * r);
                using (var chemin = new GraphicsPath()) using (var famille = new FontFamily(Titre))
                {
                    chemin.AddString(chiffre.ToString(), famille, (int)FontStyle.Bold, 190 * u, new PointF(0, 0), Juste);
                    var b = chemin.GetBounds();
                    using (var d = new Matrix()) { d.Translate(m - b.X - b.Width / 2, y - b.Y - b.Height / 2); chemin.Transform(d); }
                    using (var t = new Pen(Color.FromArgb(190, 30, 24, 46), 9 * u) { LineJoin = LineJoin.Round }) g.DrawPath(t, chemin);
                    using (var p = new SolidBrush(Color.White)) g.FillPath(p, chemin);
                }
                // Dessous : de quoi le retenir.
                var bouts = new List<Bout> { Vide(16), Touche("F8"), Vide(11), Touche("R1"), Vide(3), Touche(Droite), Vide(10), Texte(Dits.Dire("Attendre encore"), Titre, 18, FontStyle.Bold, Blanc), Vide(18) };
                float large = 0;
                foreach (var b in bouts) large += b.Large;
                float x = (float)Math.Round((l - large) / 2), y0 = c + bas - haute;
                g.TranslateTransform(0, y0);
                using (var p = new SolidBrush(Fond)) g.FillRectangle(p, x, 0, (float)Math.Round(large), haute);
                foreach (var b in bouts) { b.Peint(g, x); x += b.Large; }
            }
            Afficher(image, z.l + (z.r - z.l - l) / 2, z.t + (z.b - z.t - c) / 2 - (int)(40 * u));
        }
    }

    // ---------------------------------------------------------------- à l'écran
    public static Action<Bitmap> Essai;  // hors du jeu : l'image au lieu de l'écran
    void Afficher(Bitmap image, int x, int y)
    {
        if (Essai != null) { Essai(image); return; }
        IntPtr ecran = GetDC(IntPtr.Zero), dc = CreateCompatibleDC(ecran), b = image.GetHbitmap(Color.FromArgb(0)), avant = SelectObject(dc, b);
        try
        {
            var ou = new Win.POINT { x = x, y = y }; var taille = new Win.POINT { x = image.Width, y = image.Height }; var source = new Win.POINT();
            var melange = new MELANGE { opacite = 255, format = 1 };
            UpdateLayeredWindow(Handle, ecran, ref ou, ref taille, dc, ref source, 0, ref melange, 2);
        }
        finally { SelectObject(dc, avant); DeleteObject(b); DeleteDC(dc); ReleaseDC(IntPtr.Zero, ecran); }
    }
    [StructLayout(LayoutKind.Sequential, Pack = 1)] struct MELANGE { public byte operation, drapeaux, opacite, format; }
    [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr h);
    [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr h, IntPtr dc);
    [DllImport("gdi32.dll")] static extern IntPtr CreateCompatibleDC(IntPtr dc);
    [DllImport("gdi32.dll")] static extern bool DeleteDC(IntPtr dc);
    [DllImport("gdi32.dll")] static extern IntPtr SelectObject(IntPtr dc, IntPtr o);
    [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr o);
    [DllImport("user32.dll")] static extern bool UpdateLayeredWindow(IntPtr h, IntPtr ecran, ref Win.POINT ou, ref Win.POINT taille, IntPtr dc, ref Win.POINT source, int cle, ref MELANGE m, int f);
}
