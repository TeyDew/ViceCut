// ViceCut.exe : affiche l'interface web par-dessus la fenêtre du jeu.
// Lancé par coeur.dll, avec qui il parle ligne par ligne (entrée et sortie standard).
//
// Deux fenêtres superposées :
//   Fond : noire, porte la copie en direct de l'image du jeu (miniature DWM). Visible seulement avec l'éditeur.
//   Vue  : la page web, transparente là où elle ne dessine rien (WebView2 posé sur DirectComposition).
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows.Forms;
using Microsoft.Web.WebView2.Core;

[assembly: System.Reflection.AssemblyTitle("ViceCut")]
[assembly: System.Reflection.AssemblyVersion("0.6.2.0")]

static class Programme
{
    static readonly object verrou = new object();
    static StreamWriter sortie;

    public static void Dire(string ligne)
    {
        lock (verrou)
        {
            try { sortie.WriteLine(ligne.Replace('\n', ' ').Replace('\r', ' ')); sortie.Flush(); } catch (IOException) { }
        }
    }

    [STAThread]
    static int Main(string[] args)
    {
        Win.SetProcessDpiAwarenessContext(new IntPtr(-4)); // vrais pixels, sur tous les écrans
        sortie = new StreamWriter(Console.OpenStandardOutput(), new UTF8Encoding(false));
        var o = new Dictionary<string, string>();
        for (int i = 0; i + 1 < args.Length; i += 2) o[args[i].TrimStart('-')] = args[i + 1];
        try
        {
            SynchronizationContext.SetSynchronizationContext(new WindowsFormsSynchronizationContext());
            var hote = new Hote(o);
            hote.Demarrer();
            Application.Run();
            return hote.Code;
        }
        catch (Exception e) { Dire("log erreur fatale : " + e); return 1; }
    }
}

sealed class Fenetre : NativeWindow
{
    public delegate bool Traite(ref Message m);
    readonly Traite traite;
    public Fenetre(string nom, int style, int styleEx, IntPtr parent, Traite traite)
    {
        this.traite = traite;
        CreateHandle(new CreateParams { Caption = nom, Style = style, ExStyle = styleEx, Parent = parent, Width = 16, Height = 16 });
    }
    protected override void WndProc(ref Message m) { if (traite == null || !traite(ref m)) base.WndProc(ref m); }
}

sealed class Hote
{
    readonly IntPtr jeu;
    readonly string dossierUi, dossierDonnees, dossierMod;
    readonly string ouvre, annonce;
    readonly bool discret; // essais : ne jamais prendre le clavier
    readonly SynchronizationContext fil = SynchronizationContext.Current;
    readonly JavaScriptSerializer json = new JavaScriptSerializer { MaxJsonLength = int.MaxValue };
    readonly List<string> attente = new List<string>();
    readonly System.Windows.Forms.Timer battement = new System.Windows.Forms.Timer { Interval = 200 };
    readonly List<FileSystemWatcher> veilleurs = new List<FileSystemWatcher>();

    Fenetre fond, vue;
    CoreWebView2Environment env;
    CoreWebView2CompositionController ctl;
    IDCompositionDevice comp;
    IDCompositionTarget cible;
    IDCompositionVisual visuel;
    IntPtr miniature, crochet;
    Win.EvenementProc procCrochet;
    Win.RECT zone;             // la zone du jeu à l'écran
    double echelle = 1;
    double[] cadre;            // où la page veut l'image du jeu, en pixels CSS
    bool pagePrete, menu, editeur, montree, passif, neuf, suitSouris, fini;
    int essuyage; bool essuyee = true, chauffe;  // la page a-t-elle fini de se dessiner depuis que l'on demande à la voir ?
    readonly System.Windows.Forms.Timer secours = new System.Windows.Forms.Timer { Interval = 700 };
    public int Code;

    public Hote(Dictionary<string, string> o)
    {
        jeu = new IntPtr(long.Parse(o["jeu"]));
        dossierMod = o["mod"];
        dossierUi = Path.Combine(dossierMod, "ui");
        dossierDonnees = Path.Combine(dossierMod, "donnees");
        o.TryGetValue("ouvre", out ouvre);
        o.TryGetValue("annonce", out annonce);
        discret = o.ContainsKey("discret");
    }

    public async void Demarrer()
    {
        try { await Preparer(); }
        catch (Exception e) { Programme.Dire("log démarrage impossible : " + e); Quitter(1); }
    }

    async Task Preparer()
    {
        const int POPUP = unchecked((int)0x80000000), OUTIL = 0x80, DESSUS = 0x8, SANS_ACTIVER = 0x08000000, SANS_SURFACE = 0x00200000;
        fond = new Fenetre("ViceCut (image)", POPUP, OUTIL | DESSUS | SANS_ACTIVER, IntPtr.Zero, FondMessage);
        vue = new Fenetre("ViceCut", POPUP, OUTIL | DESSUS | SANS_SURFACE | (discret ? SANS_ACTIVER : 0), fond.Handle, VueMessage);

        var id = typeof(IDCompositionDevice).GUID;
        Marshal.ThrowExceptionForHR(Win.DCompositionCreateDevice2(IntPtr.Zero, ref id, out comp));
        comp.CreateTargetForHwnd(vue.Handle, true, out cible);
        comp.CreateVisual(out visuel);
        cible.SetRoot(visuel);

        new Thread(Lire) { IsBackground = true }.Start();

        env = await CoreWebView2Environment.CreateAsync(null, dossierDonnees, new CoreWebView2EnvironmentOptions { AreBrowserExtensionsEnabled = false, Language = "fr", AdditionalBrowserArguments = "--autoplay-policy=no-user-gesture-required" });
        ctl = await env.CreateCoreWebView2CompositionControllerAsync(vue.Handle);
        ctl.RootVisualTarget = visuel;
        secours.Tick += delegate { Devoiler(); };
        comp.Commit();
        ctl.DefaultBackgroundColor = Color.Transparent;
        ctl.ShouldDetectMonitorScaleChanges = false;
        ctl.CursorChanged += delegate { if (montree) Win.SetCursor(ctl.Cursor); };

        var w = ctl.CoreWebView2;
        w.Settings.AreDefaultContextMenusEnabled = false;
        w.Settings.AreBrowserAcceleratorKeysEnabled = false;
        w.Settings.IsStatusBarEnabled = false;
        w.Settings.IsZoomControlEnabled = false;
        w.Settings.IsPinchZoomEnabled = false;
        w.Settings.IsSwipeNavigationEnabled = false;
        w.Settings.IsGeneralAutofillEnabled = false;
        w.Settings.IsPasswordAutosaveEnabled = false;
        // La page reste dans le dossier du mod : aucune adresse extérieure. « .example » est réservé, donc jamais cherché sur
        // le réseau (avec « .local », chaque chargement attendait 2 s).
        var prises = Path.Combine(dossierMod, "prises");
        Directory.CreateDirectory(prises);
        w.SetVirtualHostNameToFolderMapping("prises.example", prises, CoreWebView2HostResourceAccessKind.Allow);
        // L'aperçu d'une vidéo, une image que le jeu vient de calculer.
        var export = Path.Combine(dossierMod, "export");
        Directory.CreateDirectory(export);
        w.SetVirtualHostNameToFolderMapping("export.example", export, CoreWebView2HostResourceAccessKind.Allow);
        // Les musiques du film : le son décodé et ses basses.
        Directory.CreateDirectory(DossierMusiques);
        w.SetVirtualHostNameToFolderMapping("musiques.example", DossierMusiques, CoreWebView2HostResourceAccessKind.Allow);
        w.SetVirtualHostNameToFolderMapping("regie.example", dossierUi, CoreWebView2HostResourceAccessKind.DenyCors);
        w.NavigationStarting += (s, e) => { if (!e.Uri.StartsWith("https://regie.example/")) e.Cancel = true; };
        w.NewWindowRequested += (s, e) => e.Handled = true;
        w.PermissionRequested += (s, e) => e.State = CoreWebView2PermissionState.Deny;
        w.WebMessageReceived += (s, e) => { try { Recevoir(e.TryGetWebMessageAsString()); } catch (Exception x) { Programme.Dire("log message refusé : " + x.Message); } };
        w.ProcessFailed += (s, e) => { Programme.Dire("log le moteur web s'est arrêté : " + e.ProcessFailedKind + " " + e.Reason); if (e.ProcessFailedKind == CoreWebView2ProcessFailedKind.BrowserProcessExited || e.ProcessFailedKind == CoreWebView2ProcessFailedKind.RenderProcessExited) Quitter(3); };

        Placer(true);
        w.Navigate("https://regie.example/index.html?menu=" + (ouvre == "menu" ? 1 : 0) + "&editeur=" + (ouvre == "editeur" ? 1 : 0)
            + (string.IsNullOrEmpty(annonce) ? "" : "&annonce=" + Uri.EscapeDataString(annonce)));

        procCrochet = PremierPlanChange;
        crochet = Win.SetWinEventHook(3, 3, IntPtr.Zero, procCrochet, 0, 0, 0); // changement de fenêtre active
        battement.Tick += delegate { Battre(); };
        battement.Start();
        Surveiller(dossierUi, "*.*", FichierUi);
        Surveiller(Path.Combine(dossierMod, "bin"), "*.*", _ => { neuf = true; DireEtat(); });
        Surveiller(dossierMod, "coeur.dll", _ => { neuf = true; DireEtat(); });
    }

    // ------------------------------------------------------------ liaison avec coeur.dll
    void Lire()
    {
        using (var entree = new StreamReader(Console.OpenStandardInput(), Encoding.UTF8))
        {
            string l;
            while ((l = entree.ReadLine()) != null) { var ligne = l; fil.Post(_ => Ordre(ligne), null); }
        }
        fil.Post(_ => Quitter(0), null); // le jeu est fermé
    }

    void Ordre(string l)
    {
        if (l.StartsWith("menu ") || l.StartsWith("manette ")) { var m = l.Split(' '); VersPage("{\"t\":\"" + m[0] + "\",\"b\":\"" + m[1] + "\"}"); }
        else if (l.StartsWith("nav ")) { var m = l.Split(' '); VersPage("{\"t\":\"nav\",\"k\":\"" + m[1] + "\",\"bas\":" + (m[2] == "1" ? "true" : "false") + ",\"qui\":\"" + m[3] + "\"}"); }
        else if (l.StartsWith("garage ")) VersPage(json.Serialize(new Dictionary<string, object> { { "t", "garage" }, { "m", l.Substring(7) } }));
        else if (l == "cacher") { Montrer(false, false); VersPage("{\"t\":\"cacher\"}"); }
        else if (l == "fin") Quitter(0);
        else if (l.StartsWith("capture ")) Capturer(l.Substring(8));
        else if (l.StartsWith("forme ") || l.StartsWith("trace ") || l.StartsWith("scene ") || l.StartsWith("fiche ") || l.StartsWith("oeil ") || l.StartsWith("trajets ") || l.StartsWith("cibles ") || l.StartsWith("lueurs ") || l.StartsWith("artifs ") || l.StartsWith("touche ") || l.StartsWith("vise ")) { int e = l.IndexOf(' '); VersPage("{\"t\":\"" + l.Substring(0, e) + "\",\"m\":\"" + l.Substring(e + 1) + "\"}"); }  // que des nombres et des lettres : rien à protéger
        else if (l.StartsWith("lecture ")) Lecture(l.Split(new[] { ' ' }, 3));
        else if (l.StartsWith("son ")) VersPage("{\"t\":\"son\",\"mod\":" + (l == "son 1" ? "true" : "false") + "}");
        else if (l.StartsWith("couche ")) Couche(l.Substring(7));
        else if (l.StartsWith("film ")) VersPage(json.Serialize(new Dictionary<string, object> { { "t", "film" }, { "m", l.Substring(5) } }));
        else if (l.StartsWith("enregistrement ")) Enregistrement(l.Split(new[] { ' ' }, 3));
    }

    // ------------------------------------------------------------ enregistrement
    Temoin temoin;

    /// « enregistrement 1 <nom> », « enregistrement 0 <nom> <durée> <personnes> <véhicules> <objets> » ou « enregistrement x <raison> ».
    void Enregistrement(string[] m)
    {
        if (m[1] == "x") { VersPage(json.Serialize(new Dictionary<string, object> { { "t", "annonce" }, { "texte", m[2] } })); return; }
        bool actif = m[1] == "1";
        if (temoin == null) temoin = new Temoin();
        var d = new Dictionary<string, object> { { "t", "enregistrement" }, { "actif", actif } };
        long ecoule = 0;
        if (m.Length > 2)
        {
            var p = m[2].Split(' ');
            d["nom"] = p[0];
            if (actif && p.Length >= 2 && long.TryParse(p[1], out ecoule)) d["ecoule"] = ecoule;
            if (p.Length >= 5) { d["duree"] = double.Parse(p[1], System.Globalization.CultureInfo.InvariantCulture); d["personnes"] = int.Parse(p[2]); d["vehicules"] = int.Parse(p[3]); d["objets"] = int.Parse(p[4]); }
        }
        if (actif && ecoule < 1000 && !discret) Photographier((string)d["nom"]);
        if (actif) temoin.Commencer(() => zone, ecoule); else temoin.Arreter();
        VersPage(json.Serialize(d));
        if (!actif) EnvoyerPrises();
    }

    /// Une piste s'ajoute à un clip (core/added_track.h) : « installe », « prepare », « compte <n> », « tourne <nom> <durée jusqu'au bout du clip> », puis « fini <nom> <durée> … » ou « x <raison> ».
    void Couche(string m)
    {
        var p = m.Split(' ');
        if (temoin == null) temoin = new Temoin();
        if (p[0] == "installe") temoin.Dire(() => zone, Temoin.Etat.Installe);
        else if (p[0] == "prepare") temoin.Dire(() => zone, Temoin.Etat.Prepare);
        else if (p[0] == "compte") temoin.Dire(() => zone, Temoin.Etat.Compte, int.Parse(p[1]));
        else if (p[0] == "tourne") temoin.Dire(() => zone, Temoin.Etat.Piste, 0, p.Length > 2 ? double.Parse(p[2], System.Globalization.CultureInfo.InvariantCulture) : 0);
        else { temoin.Arreter(); if (p[0] == "fini") EnvoyerPrises(); }
        VersPage(json.Serialize(new Dictionary<string, object> { { "t", "couche" }, { "m", m } }));
    }

    /// Une image du jeu au début de la prise, pour la reconnaître parmi les clips (prises\<nom>.jpg).
    async void Photographier(string nom)
    {
        try
        {
            await Task.Delay(350);  // le menu a fini de se fermer
            var z = zone;
            int l = z.r - z.l, h = z.b - z.t;
            if (l < 64 || h < 64) return;
            Win.SetWindowDisplayAffinity(temoin.Handle, 0x11);  // sans le témoin rouge, le temps de l'image
            await Task.Delay(50);
            using (var grand = new Bitmap(l, h))
            using (var petit = new Bitmap(640, Math.Max(1, 640 * h / l)))
            {
                using (var g = Graphics.FromImage(grand)) g.CopyFromScreen(z.l, z.t, 0, 0, grand.Size);
                Win.SetWindowDisplayAffinity(temoin.Handle, 0);
                using (var g = Graphics.FromImage(petit)) { g.InterpolationMode = System.Drawing.Drawing2D.InterpolationMode.HighQualityBicubic; g.DrawImage(grand, 0, 0, petit.Width, petit.Height); }
                petit.Save(Path.Combine(dossierMod, "prises", nom + ".jpg"), System.Drawing.Imaging.ImageFormat.Jpeg);
            }
        }
        catch (Exception e) { Programme.Dire("log image de la prise : " + e.Message); }
    }

    /// « lecture 1 <nom> <t> <joue> <prête> <présents> <manquants> <chargé, sur 100> <manquants près de la caméra> <ouverture> », « lecture 0 <ouverture> » (fermée) ou « lecture x [#<ouverture>] <raison> ».
    void Lecture(string[] m)
    {
        var d = new Dictionary<string, object> { { "t", "lecture" }, { "ouverte", m[1] == "1" } };
        if (m[1] == "retour") d["retour"] = true;  // éditeur en train de se fermer : le jeu est de nouveau en place
        if (m[1] == "0" && m.Length > 2) d["numero"] = int.Parse(m[2]);
        if (m[1] == "x")
        {
            var r = m[2].StartsWith("#") ? m[2].Split(new[] { ' ' }, 2) : null;
            if (r != null) d["numero"] = int.Parse(r[0].Substring(1));
            d["raison"] = r != null ? r[1] : m[2];
        }
        if (m[1] == "1")
        {
            var p = m[2].Split(' ');
            d["nom"] = p[0]; d["a"] = double.Parse(p[1], System.Globalization.CultureInfo.InvariantCulture);
            d["joue"] = p[2] == "1"; d["prete"] = p[3] == "1"; d["presents"] = int.Parse(p[4]); d["manquants"] = int.Parse(p[5]); d["proches"] = p.Length > 7 ? int.Parse(p[7]) : 0;
            if (p.Length > 6) d["charge"] = int.Parse(p[6]);
            if (p.Length > 8) d["numero"] = int.Parse(p[8]);
        }
        VersPage(json.Serialize(d));
    }

    /// Les résumés des prises (prises\*.json), les plus récentes d'abord.
    void EnvoyerPrises()
    {
        var liste = new List<object>();
        var dossier = Path.Combine(dossierMod, "prises");
        if (Directory.Exists(dossier))
            foreach (var f in Directory.GetFiles(dossier, "*.json"))
            {
                try
                {
                    var d = json.Deserialize<Dictionary<string, object>>(File.ReadAllText(f));
                    d["nom"] = Path.GetFileNameWithoutExtension(f);
                    d["image"] = File.Exists(Path.ChangeExtension(f, ".jpg"));
                    d["son"] = File.Exists(Path.ChangeExtension(f, ".wav"));
                    d["bruits"] = File.Exists(Path.ChangeExtension(f, ".voix"));
                    long taille = 0;  // tout ce que ce clip prend sur le disque, et rendra s'il est supprimé
                    foreach (var fin in new[] { ".prise", ".wav", ".voix", ".jpg", ".json" })
                    {
                        var i = new FileInfo(Path.ChangeExtension(f, fin));
                        if (i.Exists) taille += i.Length;
                    }
                    d["taille"] = taille;
                    liste.Add(d);
                }
                catch { }
            }
        liste.Sort((a, b) => string.CompareOrdinal((string)((Dictionary<string, object>)b)["nom"], (string)((Dictionary<string, object>)a)["nom"]));
        VersPage(json.Serialize(new Dictionary<string, object> { { "t", "prises" }, { "liste", liste } }));
    }

    /// Le résumé d'une prise, ou rien si le nom n'en désigne pas une (il vient de la page : pas de chemin déguisé).
    string Resume(string nom)
    {
        if (!System.Text.RegularExpressions.Regex.IsMatch(nom, @"^[0-9A-Za-z_-]{1,64}$")) return null;
        var f = Path.GetFullPath(Path.Combine(dossierMod, "prises", nom + ".json"));
        return File.Exists(f) ? f : null;
    }
    void Annoncer(string texte, string genre)
    {
        VersPage(json.Serialize(new Dictionary<string, object> { { "t", "annonce" }, { "texte", texte }, { "genre", genre } }));
    }
    /// Le nom donné à un clip est gardé dans son résumé (« titre ») ; ses fichiers gardent leur date. Le reste n'est pas touché.
    void Renommer(string nom, string titre)
    {
        var f = Resume(nom);
        try
        {
            if (f == null) throw new FileNotFoundException();
            var avant = File.ReadAllText(f);
            var sans = System.Text.RegularExpressions.Regex.Replace(avant, @"""titre"":""(?:[^""\\]|\\.)*"",?", "");
            int i = sans.IndexOf('{') + 1;
            var neufs = titre == "" ? sans : sans.Substring(0, i) + "\"titre\":" + json.Serialize(titre) + "," + sans.Substring(i);
            json.Deserialize<Dictionary<string, object>>(neufs);  // on n'écrit que ce qui se relira
            File.WriteAllText(f + ".tmp", neufs, new UTF8Encoding(false));
            File.Replace(f + ".tmp", f, null);
        }
        catch (Exception e)
        {
            Programme.Dire("log clip " + nom + " non renommé : " + e.Message.Replace('\n', ' ').Replace('\r', ' '));
            Annoncer("Le nom du clip n’a pas pu être gardé.", "");
            EnvoyerPrises();
        }
    }
    /// Les fichiers d'une prise vont ensemble à la corbeille. Ils peuvent être lus à cet instant (image, son) : on insiste deux secondes.
    void Supprimer(string nom)
    {
        var f = Resume(nom);
        if (f == null) { EnvoyerPrises(); return; }
        var fichiers = new List<string>();
        foreach (var fin in new[] { ".prise", ".wav", ".voix", ".jpg", ".json" })
            if (File.Exists(Path.ChangeExtension(f, fin))) fichiers.Add(Path.ChangeExtension(f, fin));
        Jeter(f, fichiers, "clip " + nom, "Clip mis à la corbeille.", "Le clip n’a pas pu être supprimé : ses fichiers sont utilisés.", EnvoyerPrises);
    }
    void Jeter(string f, List<string> fichiers, string quoi, string oui, string non, Action apres)
    {
        SynchronizationContext page = fil;
        var tri = new Thread(() =>
        {
            int r = -1;
            for (int essai = 0; essai < 8 && File.Exists(f); essai++)
            {
                if (essai > 0) Thread.Sleep(250);
                fichiers.RemoveAll(x => !File.Exists(x));
                r = Win.Corbeille(fichiers);
            }
            bool parti = !fichiers.Exists(File.Exists);
            Programme.Dire("log " + quoi + (parti ? " mis à la corbeille" : " non supprimé (" + r + ")"));
            page.Post(_ =>
            {
                Annoncer(parti ? oui : non, parti ? "bien" : "");
                apres();
            }, null);
        });
        tri.SetApartmentState(ApartmentState.STA);
        tri.IsBackground = true;
        tri.Start();
    }

    // ------------------------------------------------------------ projets (projets\<id>.json, écrits par ui/projects.js)
    string Projet(object id)
    {
        if (!System.Text.RegularExpressions.Regex.IsMatch(id as string ?? "", @"^[0-9A-Za-z_-]{1,64}$")) return null;
        return Path.Combine(dossierMod, "projets", (string)id + ".json");
    }
    bool SeLit(string f, out string texte)
    {
        texte = null;
        try { texte = File.ReadAllText(f); return json.DeserializeObject(texte) is Dictionary<string, object>; }
        catch { return false; }
    }
    /// Tous les projets. Un fichier abîmé (coupure de courant) est remplacé par son état d'avant, gardé à côté (.bak).
    void EnvoyerProjets()
    {
        var liste = new List<object>();
        var dossier = Path.Combine(dossierMod, "projets");
        if (Directory.Exists(dossier))
            foreach (var f in Directory.GetFiles(dossier, "*.json"))
            {
                string texte;
                if (Path.GetExtension(f) != ".json" || (!SeLit(f, out texte) && !SeLit(f + ".bak", out texte))) continue;
                liste.Add(new Dictionary<string, object> { { "id", Path.GetFileNameWithoutExtension(f) }, { "texte", texte } });
            }
        VersPage(json.Serialize(new Dictionary<string, object> { { "t", "projets" }, { "liste", liste } }));
    }
    /// Écrit d'un coup : le fichier est soit l'ancien, soit le nouveau, jamais une moitié.
    void EcrireSur(string f, string texte)
    {
        if (!(json.DeserializeObject(texte) is Dictionary<string, object>)) throw new InvalidDataException("projet illisible");
        Directory.CreateDirectory(Path.GetDirectoryName(f));
        using (var s = new FileStream(f + ".tmp", FileMode.Create))
        {
            var o = new UTF8Encoding(false).GetBytes(texte);
            s.Write(o, 0, o.Length);
            s.Flush(true);
        }
        string avant;
        if (!File.Exists(f)) File.Move(f + ".tmp", f);
        else File.Replace(f + ".tmp", f, SeLit(f, out avant) ? f + ".bak" : null);  // un fichier abîmé n'écrase pas le bon état d'avant
    }
    /// Les véhicules enregistrés depuis le menu (ui/garage.js) : vehicules.json, dans le dossier du mod.
    void EnvoyerVehicules()
    {
        string texte, f = Path.Combine(dossierMod, "vehicules.json");
        if (!SeLit(f, out texte) && !SeLit(f + ".bak", out texte)) texte = "{}";
        VersPage(json.Serialize(new Dictionary<string, object> { { "t", "vehicules" }, { "texte", texte } }));
    }
    void GarderVehicules(string texte)
    {
        bool ok = false;
        try { EcrireSur(Path.Combine(dossierMod, "vehicules.json"), texte); ok = true; }
        catch (Exception e) { Programme.Dire("log véhicules non écrits : " + e.Message.Replace('\n', ' ').Replace('\r', ' ')); }
        VersPage(json.Serialize(new Dictionary<string, object> { { "t", "vehiculesGardes" }, { "ok", ok } }));
    }
    void GarderProjet(object id, string texte)
    {
        bool ok = false;
        try
        {
            var f = Projet(id);
            if (f == null) throw new InvalidDataException("projet illisible");
            EcrireSur(f, texte);
            ok = true;
        }
        catch (Exception e) { Programme.Dire("log projet " + id + " non écrit : " + e.Message.Replace('\n', ' ').Replace('\r', ' ')); }
        VersPage(json.Serialize(new Dictionary<string, object> { { "t", "projetGarde" }, { "id", id }, { "ok", ok } }));
    }
    void SupprimerProjet(object id)
    {
        var f = Projet(id);
        if (f == null || !File.Exists(f)) { EnvoyerProjets(); return; }
        var fichiers = new List<string> { f };
        if (File.Exists(f + ".bak")) fichiers.Add(f + ".bak");
        Jeter(f, fichiers, "projet " + id, "Projet mis à la corbeille.", "Le projet n’a pas pu être supprimé : son fichier est utilisé.", EnvoyerProjets);
    }

    // ------------------------------------------------------------ musiques (musiques\<f>.wav et <f>.json, écrits par ViceCutVideo.exe, lus par ui/music.js)
    string DossierMusiques { get { return Path.Combine(dossierMod, "musiques"); } }
    bool musiqueEnCours;
    static bool NomMusique(string f) { return f != null && System.Text.RegularExpressions.Regex.IsMatch(f, "^[0-9a-f]{16}$"); }
    void EnvoyerMusiques()
    {
        var liste = new List<Dictionary<string, object>>();
        foreach (var x in new DirectoryInfo(DossierMusiques).GetFiles("*.json"))
        {
            var f = Path.GetFileNameWithoutExtension(x.Name);
            if (!NomMusique(f) || !File.Exists(Path.ChangeExtension(x.FullName, ".wav"))) continue;
            try
            {
                // Le début suffit : { "nom": …, "duree": …, puis la forme, longue.
                var tete = new char[1200];
                int n; using (var s = new StreamReader(x.FullName)) n = s.ReadBlock(tete, 0, tete.Length);
                var m = System.Text.RegularExpressions.Regex.Match(new string(tete, 0, n), "^(\\{\"nom\":\"(?:[^\"\\\\]|\\\\.)*\",\"duree\":[0-9.]+),");
                if (!m.Success) continue;
                var d = json.Deserialize<Dictionary<string, object>>(m.Groups[1].Value + "}");
                d["f"] = f; d["quand"] = x.CreationTimeUtc.Ticks;
                liste.Add(d);
            }
            catch (Exception e) { Programme.Dire("log musique " + f + " : " + e.Message.Replace('\n', ' ').Replace('\r', ' ')); }
        }
        liste.Sort((a, b) => ((long)b["quand"]).CompareTo((long)a["quand"]));
        foreach (var d in liste) d.Remove("quand");
        VersPage(json.Serialize(new Dictionary<string, object> { { "t", "musiques" }, { "liste", liste } }));
    }
    void DireMusique(string etat, string nom, string f = null, object duree = null, string raison = null)
    {
        VersPage(json.Serialize(new Dictionary<string, object> { { "t", "musique" }, { "etat", etat }, { "nom", nom }, { "f", f }, { "duree", duree }, { "raison", raison } }));
    }
    void AjouterMusique()
    {
        if (musiqueEnCours) return;
        var de = Dossiers.ChoisirSon(vue.Handle);
        if (de == null) return;
        var nom = Path.GetFileNameWithoutExtension(de);
        if (nom.Length > 120) nom = nom.Substring(0, 120);
        musiqueEnCours = true;
        DireMusique("lit", nom);
        SynchronizationContext page = fil;
        new Thread(() =>
        {
            string f = null, raison = null; object duree = null;
            try
            {
                // Le même fichier, importé deux fois, ne prend la place que d'un seul.
                var x = new FileInfo(de);
                using (var h = System.Security.Cryptography.SHA256.Create())
                    f = BitConverter.ToString(h.ComputeHash(Encoding.UTF8.GetBytes(x.FullName.ToLowerInvariant() + "|" + x.Length + "|" + x.LastWriteTimeUtc.Ticks)), 0, 8).Replace("-", "").ToLowerInvariant();
                var vers = Path.Combine(DossierMusiques, f);
                if (!File.Exists(vers + ".json") || !File.Exists(vers + ".wav"))
                {
                    raison = Decoder(de, vers);
                    if (raison == null)
                    {
                        File.WriteAllText(vers + ".fiche", "{\"nom\":" + json.Serialize(nom) + "," + File.ReadAllText(vers + ".tmp").Substring(1), new UTF8Encoding(false));
                        foreach (var fin in new[] { ".wav", ".json" }) if (File.Exists(vers + fin)) File.Delete(vers + fin);
                        File.Move(vers + ".son", vers + ".wav");
                        File.Move(vers + ".fiche", vers + ".json");
                    }
                    foreach (var fin in new[] { ".son", ".tmp", ".fiche" }) if (File.Exists(vers + fin)) File.Delete(vers + fin);
                }
                if (raison == null) duree = (new FileInfo(vers + ".wav").Length - 44) / 192000.0;
            }
            catch (Exception e) { raison = e.Message.Trim().TrimEnd('.'); }
            page.Post(_ =>
            {
                musiqueEnCours = false;
                Programme.Dire("log musique « " + nom + " » : " + (raison ?? "prête").Replace('\n', ' ').Replace('\r', ' '));
                EnvoyerMusiques();
                DireMusique(raison == null ? "prete" : "rate", nom, f, duree, raison);
            }, null);
        }) { IsBackground = true, Priority = ThreadPriority.BelowNormal }.Start();
    }
    /// Rend la raison de l'échec, ou rien.
    static string Decoder(string de, string vers)
    {
        var o = new ProcessStartInfo(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "ViceCutVideo.exe"), "musique \"" + de + "\" \"" + vers + ".son\" \"" + vers + ".tmp\"") { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, StandardOutputEncoding = Encoding.UTF8 };
        using (var p = Process.Start(o))
        {
            try { p.PriorityClass = ProcessPriorityClass.BelowNormal; } catch { }  // le jeu d'abord
            var dit = p.StandardOutput.ReadToEndAsync();
            if (!p.WaitForExit(180000)) { p.Kill(); return "Windows met trop longtemps à le lire"; }
            if (p.ExitCode == 0) return null;
            var m = System.Text.RegularExpressions.Regex.Match(dit.Result, @"erreur (.+?)( \(0x\w+\))?\s*$");
            return m.Success ? m.Groups[1].Value : "Windows ne sait pas lire ce fichier";
        }
    }
    void SupprimerMusique(string f)
    {
        var d = NomMusique(f) ? Path.Combine(DossierMusiques, f + ".json") : null;
        if (d == null || !File.Exists(d)) { EnvoyerMusiques(); return; }
        Jeter(d, new List<string> { d, Path.ChangeExtension(d, ".wav") }, "musique " + f, "Musique mise à la corbeille.", "La musique n’a pas pu être supprimée : son fichier est utilisé.", EnvoyerMusiques);
    }

    // ------------------------------------------------------------ vidéos rendues (ui/export.js mène, core/export.h fabrique)
    string video;  // la dernière demandée : la seule que l'on montre
    string FichierDossier { get { return Path.Combine(dossierMod, "export.txt"); } }
    string DossierVideos()
    {
        try { var d = File.ReadAllText(FichierDossier).Trim(); if (Path.IsPathRooted(d) && Directory.Exists(Path.GetPathRoot(d))) return d; }
        catch { }
        return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyVideos), "ViceCut");
    }
    static long? Libre(string dossier)
    {
        while (dossier != null && !Directory.Exists(dossier)) dossier = Path.GetDirectoryName(dossier);
        ulong libre, total, tout;
        return dossier != null && Win.GetDiskFreeSpaceExW(dossier, out libre, out total, out tout) ? (long)Math.Min(libre, long.MaxValue) : (long?)null;
    }
    /// Le dossier, ce qu'il contient déjà, la place qui reste, et si le jeu calcule tous les pixels de l'écran (réglage du menu F10 de Tequila).
    void EnvoyerVideos()
    {
        var d = DossierVideos();
        var noms = new List<string>();
        try { foreach (var f in Directory.GetFiles(d, "*.mp4")) noms.Add(Path.GetFileNameWithoutExtension(f)); }
        catch { }
        VersPage(json.Serialize(new Dictionary<string, object> { { "t", "videos" }, { "dossier", d }, { "noms", noms }, { "libre", Libre(d) }, { "ici", Libre(dossierMod) },
            { "meme", string.Equals(Path.GetPathRoot(d), Path.GetPathRoot(dossierMod), StringComparison.OrdinalIgnoreCase) }, { "reduction", Reduction() } }));
    }
    static string Reduction()
    {
        try
        {
            FileInfo dernier = null;
            foreach (var f in Directory.GetDirectories(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "app.tequila.launcher", "data")))
            {
                var i = new FileInfo(Path.Combine(f, "settings.ini"));
                if (i.Exists && (dernier == null || i.LastWriteTimeUtc > dernier.LastWriteTimeUtc)) dernier = i;
            }
            string genre = "", mode = "";
            if (dernier != null)
                foreach (var l in File.ReadAllLines(dernier.FullName))
                {
                    var p = l.Split(new[] { '=' }, 2);
                    if (p.Length == 2 && p[0].Trim() == "upscaler") genre = p[1].Trim();
                    if (p.Length == 2 && p[0].Trim() == "upscaler_mode") mode = p[1].Trim();
                }
            return genre == "dlss" ? mode : "";
        }
        catch { return ""; }
    }
    void ChoisirVideos()
    {
        var d = Dossiers.Choisir(vue.Handle, DossierVideos(), Dits.Dire("Où ranger les vidéos de ViceCut"));
        if (d != null) try { File.WriteAllText(FichierDossier, d, new UTF8Encoding(false)); } catch (Exception e) { Programme.Dire("log dossier des vidéos non gardé : " + e.Message); }
        EnvoyerVideos();
    }
    void Exporter(string nom, string ordre)
    {
        try
        {
            if (!System.Text.RegularExpressions.Regex.IsMatch(ordre, @"^[0-9a-z. ]{10,120}$")) throw new InvalidDataException("ces réglages ne vont pas");
            foreach (var c in Path.GetInvalidFileNameChars()) nom = nom.Replace(c, ' ');
            nom = nom.Trim().TrimEnd('.', ' ');
            if (nom.Length > 120) nom = nom.Substring(0, 120).Trim();
            if (nom == "" || System.Text.RegularExpressions.Regex.IsMatch(nom, @"^(con|prn|aux|nul|com\d|lpt\d)(\..*)?$", System.Text.RegularExpressions.RegexOptions.IgnoreCase)) nom = "Film " + nom;
            var d = DossierVideos();
            Directory.CreateDirectory(d);
            var f = Path.Combine(d, nom + ".mp4");
            for (int i = 2; File.Exists(f) || Directory.Exists(f); i++) f = Path.Combine(d, nom + " " + i + ".mp4");
            video = f;
            Win.SetThreadExecutionState(0x80000003);  // ni veille ni écran éteint tant que l'on rend
            Programme.Dire("lecture film ouvrir " + ordre + "|" + f);
        }
        catch (Exception e) { VersPage(json.Serialize(new Dictionary<string, object> { { "t", "film" }, { "m", "rate le dossier des vidéos ne laisse pas écrire (" + e.Message.Trim().TrimEnd('.') + ")" } })); }
    }
    void MontrerVideo()
    {
        if (video == null) return;
        var quoi = File.Exists(video) ? "/select,\"" + video + "\"" : "\"" + Path.GetDirectoryName(video) + "\"";
        try { Process.Start("explorer.exe", quoi); } catch (Exception e) { Programme.Dire("log explorateur : " + e.Message); }
    }

    // ------------------------------------------------------------ liaison avec la page
    void VersPage(string message)
    {
        if (!pagePrete) { attente.Add(message); return; }
        ctl.CoreWebView2.PostWebMessageAsJson(message);
    }

    void DireEtat()
    {
        int l = Math.Max(1, zone.r - zone.l), h = Math.Max(1, zone.b - zone.t);
        VersPage(json.Serialize(new Dictionary<string, object> { { "t", "etat" }, { "version", typeof(Programme).Assembly.GetName().Version.ToString(3) + " beta" }, { "l", l }, { "h", h }, { "neuf", neuf } }));
    }

    void Recevoir(string texte)
    {
        var m = json.Deserialize<Dictionary<string, object>>(texte);
        switch ((string)m["t"])
        {
            case "pret":
                pagePrete = true;
                DireEtat();
                foreach (var a in attente) ctl.CoreWebView2.PostWebMessageAsJson(a);
                attente.Clear();
                Programme.Dire("pret");
                if (!montree && !chauffe) { chauffe = true; ctl.IsVisible = true; Attendre(); }  // la première fois prend près d'une seconde : tout de suite, fenêtre fermée
                break;
            case "dessine": if (Convert.ToInt32(m["n"]) == essuyage) Devoiler(); break;
            case "langue": Dits.Mettre(m["dits"] as Dictionary<string, object>); break;
            case "vue": Montrer((bool)m["menu"], (bool)m["editeur"]); break;
            case "cadre":
                cadre = new[] { Convert.ToDouble(m["x"]), Convert.ToDouble(m["y"]), Convert.ToDouble(m["l"]), Convert.ToDouble(m["h"]) };
                PlacerMiniature();
                break;
            case "enregistrer": Programme.Dire("enregistrer"); break;
            case "prises": EnvoyerPrises(); break;
            case "renommer": Renommer((string)m["nom"], (string)m["titre"]); break;
            case "supprimer": Supprimer((string)m["nom"]); break;
            case "projets": EnvoyerProjets(); break;
            case "vehicules": EnvoyerVehicules(); break;
            case "vehiculesGarder": GarderVehicules((string)m["texte"]); break;
            case "projetGarder": GarderProjet(m["id"], (string)m["texte"]); break;
            case "projetSupprimer": SupprimerProjet(m["id"]); break;
            case "videos": EnvoyerVideos(); break;
            case "choisirVideos": ChoisirVideos(); break;
            case "exporter": Exporter((string)m["nom"], (string)m["ordre"]); break;
            case "exportFini": Win.SetThreadExecutionState(0x80000000); break;
            case "montrerVideo": MontrerVideo(); break;
            case "log": Programme.Dire("log page : " + ((string)m["m"]).Replace('\n', ' ').Replace('\r', ' ')); break;
            case "garage": Programme.Dire("garage " + ((string)m["ordre"]).Replace('\n', ' ').Replace('\r', ' ')); break;
            case "musiques": EnvoyerMusiques(); break;
            case "musiqueAjouter": AjouterMusique(); break;
            case "musiqueSupprimer": SupprimerMusique(m["f"] as string); break;
            case "niveau": Programme.Dire("niveau " + Convert.ToDouble(m["v"]).ToString("0.###", CultureInfo.InvariantCulture)); break;
            case "muet": Programme.Dire("muet " + ((bool)m["oui"] ? "1" : "0")); break;
            case "lecture": Programme.Dire("lecture " + ((string)m["ordre"]).Replace('\n', ' ').Replace('\r', ' ')); break;
            case "recharger": Programme.Dire("recharger " + (m.ContainsKey("ouvre") ? (string)m["ouvre"] : editeur ? "editeur" : "menu")); break;
        }
    }

    // ------------------------------------------------------------ affichage
    /// Rendu visible, le moteur web montre d'abord son fond à lui, un aplat gris sur tout l'écran, jusqu'à ce que la page se dessine : 0,7 s la première
    /// fois. L'image de la page n'est donc accrochée à la fenêtre qu'une fois qu'elle répond.
    void Attendre()
    {
        essuyage++; essuyee = false;
        cible.SetRoot(null); comp.Commit();
        VersPage("{\"t\":\"dessine\",\"n\":" + essuyage + "}");
        secours.Stop(); secours.Start();  // une page en panne se voit quand même
    }
    void Devoiler()
    {
        if (essuyee) return;
        essuyee = true; secours.Stop();
        cible.SetRoot(visuel); comp.Commit();
        if (!montree) ctl.IsVisible = false;
    }

    void Montrer(bool m, bool e)
    {
        menu = m; editeur = e;
        bool voulue = m || e;
        if (voulue) Placer(false);
        // Le menu en jeu ne prend ni la souris ni le clavier : les clics le traversent, ses touches lui arrivent par le coeur.
        bool p = m && !e;
        if (p != passif || voulue != montree)
        {
            bool rendre = p && !passif && montree && Win.GetForegroundWindow() == vue.Handle;
            passif = p;
            const int LAYERED = 0x80000, TRAVERSE = 0x20, INACTIVE = 0x8000000;
            int s = Win.GetWindowLong(vue.Handle, -20);
            Win.SetWindowLong(vue.Handle, -20, p ? s | LAYERED | TRAVERSE | INACTIVE : s & ~(LAYERED | TRAVERSE | (discret ? 0 : INACTIVE)));
            if (p) Win.SetLayeredWindowAttributes(vue.Handle, 0, 255, 2);
            if (rendre && !discret) Win.SetForegroundWindow(jeu);
            Programme.Dire("passif " + (p ? 1 : 0));
            Programme.Dire("visible " + (voulue && !p ? 1 : 0));
        }
        if (voulue != montree)
        {
            montree = voulue;
            ctl.IsVisible = voulue;
            if (voulue && pagePrete) Attendre();
        }
        Programme.Dire("vue " + (m ? 1 : 0) + " " + (e ? 1 : 0));
        if (voulue)
        {
            PlacerMiniature();
            Win.ShowWindow(fond.Handle, e ? 4 : 0);
            Win.ShowWindow(vue.Handle, 4);
            Dessus(true);
            if (!discret && !passif && Win.GetForegroundWindow() != vue.Handle) Programme.Dire("devant " + vue.Handle.ToInt64());
        }
        else
        {
            bool aNous = Win.GetForegroundWindow() == vue.Handle;
            Win.ShowWindow(vue.Handle, 0);
            Win.ShowWindow(fond.Handle, 0);
            if (aNous && !discret) Win.SetForegroundWindow(jeu); // le clavier retourne au jeu
        }
    }

    /// Au-dessus de tout tant que le jeu ou nous sommes actifs ; sinon on laisse passer les autres programmes.
    void Dessus(bool oui)
    {
        var place = new IntPtr(oui ? -1 : -2);
        Win.SetWindowPos(fond.Handle, place, 0, 0, 0, 0, 0x13);
        Win.SetWindowPos(vue.Handle, place, 0, 0, 0, 0, 0x13);
    }

    void PremierPlanChange(IntPtr c, uint ev, IntPtr h, int o, int en, uint t, uint quand)
    {
        if (!montree || fini) return;
        uint pid; Win.GetWindowThreadProcessId(h, out pid);
        if (pid == Process.GetCurrentProcess().Id) Dessus(true);
        else if (h == jeu) { Dessus(true); if (!discret && !passif) Programme.Dire("devant " + vue.Handle.ToInt64()); }
        else Dessus(false);
    }

    /// Recouvre exactement la zone de jeu. L'échelle garde des textes lisibles en 1440p et en 4K.
    void Placer(bool force)
    {
        Win.RECT r; var p = new Win.POINT();
        if (!Win.GetClientRect(jeu, out r) || r.r < 64 || r.b < 64) return;
        Win.ClientToScreen(jeu, ref p);
        var z = new Win.RECT { l = p.x, t = p.y, r = p.x + r.r, b = p.y + r.b };
        if (!force && z.Equals(zone)) return;
        bool taille = z.r - z.l != zone.r - zone.l || z.b - z.t != zone.b - zone.t;
        zone = z;
        foreach (var f in new[] { fond, vue }) Win.SetWindowPos(f.Handle, IntPtr.Zero, z.l, z.t, r.r, r.b, 0x14);
        if (!taille && !force) return;
        echelle = Math.Max(1, r.b / 1200.0);
        ctl.RasterizationScale = echelle;
        ctl.Bounds = new Rectangle(0, 0, r.r, r.b);
        if (pagePrete) DireEtat();
    }

    void PlacerMiniature()
    {
        if (!editeur || cadre == null) return;
        if (miniature == IntPtr.Zero)
        {
            int hr = Win.DwmRegisterThumbnail(fond.Handle, jeu, out miniature);
            if (hr != 0) { miniature = IntPtr.Zero; Programme.Dire("log image du jeu indisponible : " + hr.ToString("x8")); return; }
        }
        var d = new Win.RECT { l = Px(cadre[0]), t = Px(cadre[1]), r = Px(cadre[0] + cadre[2]), b = Px(cadre[1] + cadre[3]) };
        var pr = new Win.MINIATURE { drapeaux = 0x1 | 0x4 | 0x8 | 0x10, destination = d, opacite = 255, visible = true, clientSeul = true };
        Win.DwmUpdateThumbnailProperties(miniature, ref pr);
    }
    int Px(double v) { return (int)Math.Round(v * echelle); }

    void Battre()
    {
        if (!Win.IsWindow(jeu)) { Quitter(0); return; }
        if (!montree) return;
        if (Win.IsIconic(jeu)) return;
        Placer(false);
    }

    // ------------------------------------------------------------ souris et fenêtres
    bool FondMessage(ref Message m)
    {
        if (m.Msg == 0x14) // effacement du fond : noir
        {
            Win.RECT r; Win.GetClientRect(m.HWnd, out r);
            Win.FillRect(m.WParam, ref r, Win.GetStockObject(4));
            m.Result = new IntPtr(1);
            return true;
        }
        return false;
    }

    bool VueMessage(ref Message m)
    {
        const int BOUGE = 0x200, MOLETTE = 0x20A, MOLETTE_H = 0x20E, SORT = 0x2A3;
        if (ctl == null) return false;
        if (m.Msg == 0x20) { if (((long)m.LParam & 0xffff) == 1) { Win.SetCursor(ctl.Cursor); m.Result = new IntPtr(1); return true; } return false; }
        if (m.Msg == 0x7) { ctl.MoveFocus(CoreWebView2MoveFocusReason.Programmatic); return true; }
        if (m.Msg == 0x10) { m.Result = IntPtr.Zero; return true; } // Alt+F4 ne ferme pas l'interface
        if ((m.Msg < BOUGE || m.Msg > MOLETTE_H) && m.Msg != SORT) return false;

        long wp = (long)m.WParam, lp = (long)m.LParam;
        var pt = new Win.POINT { x = (short)(lp & 0xffff), y = (short)((lp >> 16) & 0xffff) };
        uint donnee = 0;
        if (m.Msg == MOLETTE || m.Msg == MOLETTE_H) { Win.ScreenToClient(m.HWnd, ref pt); donnee = (uint)(short)((wp >> 16) & 0xffff); }
        else if (m.Msg >= 0x20B && m.Msg <= 0x20D) donnee = (uint)((wp >> 16) & 0xffff);
        if (m.Msg == BOUGE && !suitSouris)
        {
            var s = new Win.SUIVI { taille = Marshal.SizeOf(typeof(Win.SUIVI)), drapeaux = 2, fenetre = m.HWnd };
            suitSouris = Win.TrackMouseEvent(ref s);
        }
        if (m.Msg == SORT) { suitSouris = false; pt = new Win.POINT(); }
        if (m.Msg == 0x201 || m.Msg == 0x204 || m.Msg == 0x207) Win.SetCapture(m.HWnd);
        if (m.Msg == 0x202 || m.Msg == 0x205 || m.Msg == 0x208) Win.ReleaseCapture();
        ctl.SendMouseInput((CoreWebView2MouseEventKind)m.Msg, (CoreWebView2MouseEventVirtualKeys)(m.Msg == SORT ? 0 : wp & 0xffff), donnee, new Point(pt.x, pt.y));
        m.Result = IntPtr.Zero;
        return true;
    }

    // ------------------------------------------------------------ rechargement à chaud des fichiers
    void Surveiller(string dossier, string filtre, Action<string> action)
    {
        if (!Directory.Exists(dossier)) return;
        System.Threading.Timer t = null; string dernier = null; var css = true;
        t = new System.Threading.Timer(_ => { var d = css ? dernier : "tout"; css = true; fil.Post(__ => { if (!fini) action(d); }, null); });
        FileSystemEventHandler vu = (s, e) => { if (e.Name.StartsWith("garage", StringComparison.OrdinalIgnoreCase) && !e.Name.EndsWith(".js") && !e.Name.EndsWith(".json")) return;  // les photos des véhicules
            dernier = e.Name; css &= e.Name.EndsWith(".css"); t.Change(250, Timeout.Infinite); };
        var v = new FileSystemWatcher(dossier, filtre) { NotifyFilter = NotifyFilters.LastWrite | NotifyFilters.FileName };
        v.Changed += vu; v.Created += vu; v.Renamed += (s, e) => vu(s, e);
        v.EnableRaisingEvents = true;
        veilleurs.Add(v);
    }

    async void FichierUi(string nom)
    {
        try
        {
            if (nom != null && nom.EndsWith(".css")) { VersPage("{\"t\":\"css\"}"); return; }
            pagePrete = false;
            await ctl.CoreWebView2.CallDevToolsProtocolMethodAsync("Page.reload", "{\"ignoreCache\":true}");
            VersPage("{\"t\":\"annonce\",\"texte\":\"Interface mise à jour.\",\"genre\":\"bien\"}");
        }
        catch (Exception e) { Programme.Dire("log mise à jour de la page : " + e.Message); }
    }

    async void Capturer(string chemin)
    {
        try
        {
            using (var f = File.Create(chemin)) await ctl.CoreWebView2.CapturePreviewAsync(CoreWebView2CapturePreviewImageFormat.Png, f);
            Programme.Dire("capture " + chemin);
        }
        catch (Exception e) { Programme.Dire("log capture : " + e.Message); }
    }

    // ------------------------------------------------------------ fin
    async void Quitter(int code)
    {
        if (fini) return;
        fini = true; Code = code;
        battement.Stop();
        foreach (var v in veilleurs) v.Dispose();
        if (crochet != IntPtr.Zero) Win.UnhookWinEvent(crochet);
        if (miniature != IntPtr.Zero) Win.DwmUnregisterThumbnail(miniature);
        try
        {
            bool aNous = Win.GetForegroundWindow() == vue.Handle;
            Win.ShowWindow(vue.Handle, 0); Win.ShowWindow(fond.Handle, 0);
            if (aNous) Win.SetForegroundWindow(jeu);
            if (ctl != null && code != 3)
            {
                // On attend la vraie fin du moteur web : la version suivante réutilise le même dossier.
                var partie = new TaskCompletionSource<bool>();
                env.BrowserProcessExited += delegate { partie.TrySetResult(true); };
                ctl.Close();
                await Task.WhenAny(partie.Task, Task.Delay(1500));
            }
        }
        catch (Exception e) { Programme.Dire("log fermeture : " + e.Message); }
        Application.ExitThread();
    }
}

[ComImport, Guid("C37EA93A-E7AA-450D-B16F-9746CB0407F3"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
interface IDCompositionDevice
{
    void Commit();
    void WaitForCommitCompletion();
    void GetFrameStatistics(IntPtr s);
    void CreateTargetForHwnd(IntPtr fenetre, [MarshalAs(UnmanagedType.Bool)] bool dessus, out IDCompositionTarget cible);
    void CreateVisual(out IDCompositionVisual visuel);
}
[ComImport, Guid("eacdd04c-117e-4e17-88f4-d1b12b0e3d89"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
interface IDCompositionTarget { void SetRoot(IDCompositionVisual visuel); }
[ComImport, Guid("4d93059d-097b-4651-9a60-f0f25116e2f3"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
interface IDCompositionVisual { }

/// La fenêtre de Windows pour choisir un dossier.
static class Dossiers
{
    [ComImport, Guid("DC1C5A9C-E88A-4dde-A5A1-60F82A20AEF7")] class Fenetre { }
    [ComImport, Guid("42f85136-db7e-439c-85f1-e4075d135fc8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    interface IFileDialog
    {
        [PreserveSig] int Show(IntPtr parent);
        void SetFileTypes(uint n, IntPtr t); void SetFileTypeIndex(uint i); void GetFileTypeIndex(out uint i); void Advise(IntPtr e, out uint c); void Unadvise(uint c);
        void SetOptions(uint o); void GetOptions(out uint o); void SetDefaultFolder(IShellItem d); void SetFolder(IShellItem d); void GetFolder(out IShellItem d); void GetCurrentSelection(out IShellItem d);
        void SetFileName([MarshalAs(UnmanagedType.LPWStr)] string n); void GetFileName([MarshalAs(UnmanagedType.LPWStr)] out string n); void SetTitle([MarshalAs(UnmanagedType.LPWStr)] string t);
        void SetOkButtonLabel([MarshalAs(UnmanagedType.LPWStr)] string t); void SetFileNameLabel([MarshalAs(UnmanagedType.LPWStr)] string t); void GetResult(out IShellItem r);
    }
    [ComImport, Guid("43826D1E-E718-42EE-BC55-A1E261C37BFE"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    interface IShellItem { void BindToHandler(IntPtr b, ref Guid g, ref Guid i, out IntPtr r); void GetParent(out IShellItem p); void GetDisplayName(uint n, [MarshalAs(UnmanagedType.LPWStr)] out string s); }
    [DllImport("shell32.dll", CharSet = CharSet.Unicode)] static extern int SHCreateItemFromParsingName(string n, IntPtr b, ref Guid i, out IShellItem r);

    /// Un son de l'ordinateur ; la fenêtre s'ouvre dans « Musique » la première fois, puis là où l'on était.
    public static string ChoisirSon(IntPtr parent)
    {
        var f = (IFileDialog)new Fenetre();
        var textes = new[] { Dits.Dire("Musiques et vidéos"), "*.mp3;*.wav;*.m4a;*.aac;*.flac;*.ogg;*.opus;*.wma;*.mp4;*.m4v;*.mov;*.mkv;*.webm", Dits.Dire("Tous les fichiers"), "*.*" };
        var types = Marshal.AllocCoTaskMem(IntPtr.Size * textes.Length);
        for (int i = 0; i < textes.Length; i++) Marshal.WriteIntPtr(types, i * IntPtr.Size, Marshal.StringToCoTaskMemUni(textes[i]));
        try
        {
            uint o; f.GetOptions(out o);
            f.SetOptions(o | 0x40 | 0x800 | 0x1000);  // un vrai fichier, qui existe
            f.SetFileTypes((uint)textes.Length / 2, types);
            f.SetTitle(Dits.Dire("Choisis une musique"));
            f.SetOkButtonLabel(Dits.Dire("Importer"));
            var g = typeof(IShellItem).GUID; IShellItem d;
            if (SHCreateItemFromParsingName(Environment.GetFolderPath(Environment.SpecialFolder.MyMusic), IntPtr.Zero, ref g, out d) == 0) f.SetDefaultFolder(d);
            if (f.Show(parent) != 0) return null;
            string chemin; f.GetResult(out d); d.GetDisplayName(0x80058000, out chemin);
            return chemin;
        }
        catch (Exception e) { Programme.Dire("log choix d'une musique : " + e.Message); return null; }
        finally
        {
            Marshal.ReleaseComObject(f);
            for (int i = 0; i < textes.Length; i++) Marshal.FreeCoTaskMem(Marshal.ReadIntPtr(types, i * IntPtr.Size));
            Marshal.FreeCoTaskMem(types);
        }
    }
    public static string Choisir(IntPtr parent, string depart, string titre)
    {
        var f = (IFileDialog)new Fenetre();
        try
        {
            uint o; f.GetOptions(out o);
            f.SetOptions(o | 0x20 | 0x40 | 0x800);  // un dossier, sur un vrai disque, qui existe
            f.SetTitle(titre);
            f.SetOkButtonLabel(Dits.Dire("Choisir ce dossier"));
            while (depart != null && !Directory.Exists(depart)) depart = Path.GetDirectoryName(depart);
            var g = typeof(IShellItem).GUID; IShellItem d;
            if (depart != null && SHCreateItemFromParsingName(depart, IntPtr.Zero, ref g, out d) == 0) f.SetFolder(d);
            if (f.Show(parent) != 0) return null;
            string chemin; f.GetResult(out d); d.GetDisplayName(0x80058000, out chemin);
            return chemin;
        }
        catch (Exception e) { Programme.Dire("log choix du dossier : " + e.Message); return null; }
        finally { Marshal.ReleaseComObject(f); }
    }
}

static class Win
{
    [DllImport("kernel32.dll")] public static extern uint SetThreadExecutionState(uint e);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] public static extern bool GetDiskFreeSpaceExW(string d, out ulong libre, out ulong total, out ulong tout);
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    struct OPERATION { public IntPtr fenetre; public uint quoi; public string de, vers; public ushort drapeaux; public int annulee; public IntPtr noms; public string titre; }
    [DllImport("shell32.dll", CharSet = CharSet.Unicode)] static extern int SHFileOperationW(ref OPERATION o);
    /// Supprimer, en gardant de quoi annuler, sans question ni fenêtre ; Windows prévient quand même si un fichier devait disparaître pour de bon.
    public static int Corbeille(List<string> fichiers)
    {
        if (fichiers.Count == 0) return 0;
        var o = new OPERATION { quoi = 3, de = string.Join("\0", fichiers) + "\0", drapeaux = 0x4 | 0x10 | 0x40 | 0x400 | 0x4000 };
        int r = SHFileOperationW(ref o);
        return r != 0 ? r : o.annulee;
    }
    [DllImport("user32.dll")] public static extern bool SetWindowDisplayAffinity(IntPtr h, uint a);
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int l, t, r, b; }
    [StructLayout(LayoutKind.Sequential)] public struct POINT { public int x, y; }
    [StructLayout(LayoutKind.Sequential)] public struct SUIVI { public int taille, drapeaux; public IntPtr fenetre; public int delai; }
    [StructLayout(LayoutKind.Sequential, Pack = 1)]
    public struct MINIATURE
    {
        public int drapeaux; public RECT destination, source; public byte opacite;
        [MarshalAs(UnmanagedType.Bool)] public bool visible; [MarshalAs(UnmanagedType.Bool)] public bool clientSeul;
    }
    public delegate void EvenementProc(IntPtr crochet, uint ev, IntPtr fenetre, int objet, int enfant, uint fil, uint quand);

    [DllImport("dcomp.dll")] public static extern int DCompositionCreateDevice2(IntPtr rendu, ref Guid id, out IDCompositionDevice d);
    [DllImport("dwmapi.dll")] public static extern int DwmRegisterThumbnail(IntPtr dest, IntPtr source, out IntPtr id);
    [DllImport("dwmapi.dll")] public static extern int DwmUnregisterThumbnail(IntPtr id);
    [DllImport("dwmapi.dll")] public static extern int DwmUpdateThumbnailProperties(IntPtr id, ref MINIATURE p);
    [DllImport("gdi32.dll")] public static extern IntPtr GetStockObject(int i);
    [DllImport("user32.dll")] public static extern int FillRect(IntPtr dc, ref RECT r, IntPtr pinceau);
    [DllImport("user32.dll")] public static extern bool SetProcessDpiAwarenessContext(IntPtr v);
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
    [DllImport("user32.dll")] public static extern bool ScreenToClient(IntPtr h, ref POINT p);
    [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr apres, int x, int y, int l, int ha, uint f);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int c);
    [DllImport("user32.dll")] public static extern int GetWindowLong(IntPtr h, int quoi);
    [DllImport("user32.dll")] public static extern int SetWindowLong(IntPtr h, int quoi, int v);
    [DllImport("user32.dll")] public static extern bool SetLayeredWindowAttributes(IntPtr h, uint cle, byte alpha, uint quoi);
    [DllImport("user32.dll")] public static extern bool IsWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] public static extern IntPtr SetCursor(IntPtr c);
    [DllImport("user32.dll")] public static extern IntPtr SetCapture(IntPtr h);
    [DllImport("user32.dll")] public static extern bool ReleaseCapture();
    [DllImport("user32.dll")] public static extern bool TrackMouseEvent(ref SUIVI s);
    [DllImport("user32.dll")] public static extern IntPtr SetWinEventHook(uint min, uint max, IntPtr mod, EvenementProc p, uint pid, uint tid, uint f);
    [DllImport("user32.dll")] public static extern bool UnhookWinEvent(IntPtr h);
}
