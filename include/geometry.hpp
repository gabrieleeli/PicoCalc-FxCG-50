#pragma once
// Nucleo di Geometry (v1.19.0: parita' con il capitolo 14 del manuale fx-CG50;
// solo Pimoroni Pico Plus 2 W). Descrizione del comportamento in
// docs/reports/ANALISI_FONTI_v1.19.0.md; nessun codice o testo Casio.
//
// Modello: oggetti con un id stabile, un tipo (Kind), una definizione (Def),
// i genitori e i propri scalari liberi. I genitori hanno sempre un id minore
// e gli oggetti sono in ordine di id: l'ordine del vettore e' un ordine
// topologico del grafo delle dipendenze. La geometria calcolata (Shape) e'
// una cache: recompute() la rifa' tutta o solo per i discendenti di cio' che
// e' cambiato (ricalcolo incrementale). Un oggetto che non si puo' calcolare
// (rette parallele, cerchi concentrici, punti coincidenti) e' "indefinito":
// non si disegna e torna appena la configurazione lo permette.
//
// Funzioni pure su State: il disegno, i tasti e i file sono nel controller
// (src/apps/geometry_app.cpp). Gli errori sono MathError con il messaggio
// della fx-CG50 ("Memory ERROR", "Argument ERROR", "Math ERROR").
#include "step_task.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace fx::conicmath { struct Pt; struct Canonical; struct Fit; }

namespace fx::geo {

using Id = std::uint16_t;
constexpr Id NoId = 0;

// ---- limiti (P04) ---------------------------------------------------------------------
std::size_t maxObjects() noexcept;                 // 1000 con la PSRAM, 250 solo SRAM
constexpr std::size_t MaxVertices = 50;            // vertici di un poligono
constexpr std::size_t MaxAnimations = 16;
constexpr std::size_t MaxColumns = 26;             // colonne della tabella delle animazioni
constexpr std::size_t MaxRows = 100;               // righe (= Steps massimo)
constexpr std::size_t MaxLocks = 64;
constexpr std::size_t MaxText = 31;                // Text
constexpr std::size_t MaxLabel = 14;               // etichette e nomi delle misure incollate
constexpr std::size_t MaxFormula = 128;            // f(x) ed Expression
constexpr int MinSteps = 2, MaxSteps = 100;
constexpr double MinT = -10, MaxT = 10;            // t0, t1 delle animazioni (funzioni: x)
constexpr double MinDilation = 0.1, MaxDilation = 10;
constexpr int MinNgon = 3, MaxNgon = 12;

// ---- tolleranze dichiarate (ANALISI_FONTI §4.4) -----------------------------------
constexpr double EpsParallel = 1e-12;              // |sin| tra le direzioni: rette parallele
constexpr double EpsTangent = 1e-9;                // |d - r| <= eps*s: tangenza (radice doppia)
constexpr double EpsConcentric = 1e-12;            // |C1C2| <= eps*s: cerchi concentrici
constexpr double EpsParam = 1e-9;                  // parametro dei segmenti in [-eps, 1+eps]
constexpr double EpsAngle = 1e-9;                  // ampiezza degli archi (rad)
constexpr double EpsCoincident = 1e-12;            // |AB| <= eps*s: punti coincidenti
constexpr double EpsYesNo = 1e-9;                  // incidenza, tangenza, congruenza
constexpr double EpsSolve = 1e-10;                 // residuo del risolutore dei blocchi

// v1.25.0: Conic (13) e Locus (14), solo nel formato 3.
enum class Kind : std::uint8_t { Point = 0, Segment, Line, Ray, Vector, Circle, Arc, Polygon, Function, Text, Measure, Expression, Transform, Conic, Locus, Count };
enum class Def : std::uint8_t {
    // punti
    Free = 0, On, Midpoint, Intersection, Image, RectVertex, SquareVertex, IsoApex, NgonVertex, ArcEnd,
    // linee (Segment, Line, Ray, Vector)
    TwoPoints, PerpBisector, Perpendicular, Parallel, AngleBisector, Tangent, ImageCurve,
    // circonferenze, archi, poligoni, funzioni
    CircleCP, ArcCSE, Semicircle, Arc3, PolygonV, FunctionX,
    // testi
    TextAt, MeasureAt, ExpressionAt,
    // trasformazioni
    Reflect, Translate, TranslateVec, Rotate, Dilate, Symmetry,
    // v1.25.0: geometria analitica del piano (ANALISI_FONTI_v1.25.0 §7.1), valori 32-51.
    // Punti: tre vertici (Centroid...Orthocenter); Foot {linea, punto} o {P, A, B};
    // RatioPoint {A, B} o {segmento} con vars {k}; TangentPoint {circonferenza, punto}, flag ramo.
    Centroid, Circumcenter, Incenter, Orthocenter, Foot, RatioPoint, TangentPoint,
    // Rette: EulerLine {3 punti}; RadicalAxis e CommonTangent {2 circonferenze} (flag 0-1
    // esterne, 2-3 interne); TangentFrom {circonferenza, punto} (flag ramo); PointSlope {punto}
    // vars {m} (flag 1 verticale); LineEq vars {a, b, c}; PencilLine {punto} e PencilParallel {linea} vars {k}.
    EulerLine, RadicalAxis, CommonTangent, TangentFrom, PointSlope, LineEq, PencilLine, PencilParallel,
    // Circonferenze: tre vertici; CircleEq vars {xc, yc, r}; PencilCircle {2 circonferenze} vars {k}.
    Circumcircle, Incircle, NinePoint, CircleEq, PencilCircle,
    // v1.25.0 parti 6-7 (ANALISI_FONTI_v1.25.0 §7.1), valori 52-64. Coniche: ConicFD {fuoco, direttrice};
    // ConicVF {vertice, fuoco}; EllipseFoci e HyperbolaFoci {F1, F2, P}; Conic5 {5 punti};
    // ConicEq vars {A, B, C, D, E, F}. Elementi legati (genitore: la conica): ConicFocus (flag 0-1),
    // ConicVertex (flag 0-3), ConicCenter (punti); ConicAxis, ConicDirectrix, ConicAsymptote (rette,
    // flag 0-1). Luogo {punto motore legato a un percorso, punto dipendente}.
    // Le coniche entrano anche in On, Intersection (flag 0-3 con una circonferenza), Tangent,
    // TangentPoint, TangentFrom (ramo) e ImageCurve.
    ConicFD, ConicVF, EllipseFoci, HyperbolaFoci, Conic5, ConicEq,
    ConicFocus, ConicVertex, ConicCenter, ConicAxis, ConicDirectrix, ConicAsymptote, Locus,
    Count
};
const char* kindName(Kind k) noexcept;             // "Punto", "Segmento"...
const char* defName(Def d) noexcept;               // v1.25.0: nome della costruzione analitica ("" per le altre)
bool isPencil(Def d) noexcept;                     // PencilLine, PencilParallel, PencilCircle (k animabile)

// Colori della tavolozza del progetto (0 nero, 1 blu, 2 rosso, 3 magenta, 4 verde, 5 ciano, 6 giallo).
constexpr std::uint8_t ColorCount = 7, NoArea = 0xFF;
enum class LineStyle : std::uint8_t { Normal = 0, Thick, Thin, Broken, Dot, Count };
struct Style {
    std::uint8_t line{1};                          // colore delle linee (blu)
    LineStyle lineStyle{LineStyle::Normal};
    std::uint8_t area{NoArea};                     // colore dell'area (NoArea = Clear)
    std::uint8_t paint{0};                         // 0 Normal, 1 Lighter
    std::uint8_t chars{0};                         // colore del testo e delle etichette
    bool operator==(const Style& o) const noexcept {
        return line == o.line && lineStyle == o.lineStyle && area == o.area && paint == o.paint && chars == o.chars;
    }
};

// Geometria calcolata. Point/Text/Measure: a[0], a[1]. Linee: (a0, a1) -> (a2, a3).
// Circle: centro a0, a1, raggio a2, angolo del punto che la definisce a3.
// Arc: centro, raggio, angolo iniziale a3, ampiezza a4 (> 0 antiorario, < 0 orario).
// Transform: la mappa affine x' = a0 x + a1 y + a4, y' = a2 x + a3 y + a5.
// v1.25.0 Conic: forma canonica (conic_math.hpp) centro/vertice a0, a1, asse focale a2,
// a (p per la parabola) a3, b a4, tipo a5 (0 ellisse, 1 parabola, 2 iperbole).
// Locus: a0, a1 il primo campione definito; i campioni nella cache dell'oggetto.
struct Shape {
    bool ok{false};
    double a[6]{};
};
struct FunctionCache;                               // albero dell'espressione di f(x) (geometry.cpp)
struct LocusCache;                                  // v1.25.0: campioni e riconoscimento del luogo (geometry_conic.cpp)

struct Object {
    Id id{NoId};
    Kind kind{Kind::Point};
    Def def{Def::Free};
    std::uint8_t flag{0};      // ramo (Intersection, AngleBisector), verso (archi: 1 orario), n (NgonVertex),
                               // tipo di misura (MeasureAt), tipo di linea (ImageCurve: Kind della linea),
                               // ramo (TangentPoint, TangentFrom, CommonTangent), verticale (PointSlope)
    std::uint8_t flag2{0};     // k (NgonVertex), vertice (RectVertex/SquareVertex), segno d'angolo (MeasureAt)
    std::vector<Id> parents;
    std::vector<double> vars;  // scalari liberi (Free x,y; On t; RectVertex w; IsoApex h; ArcEnd phi;
                               // Translate dx,dy; Rotate angolo in radianti; Dilate k; testi: posizione;
                               // v1.25.0: RatioPoint k, PointSlope m, LineEq a,b,c, CircleEq xc,yc,r, fasci k)
    std::string label;         // etichetta (A, B...; nome della misura incollata)
    std::string text;          // Text, f(x), Expression
    Style style;
    bool hidden{false};
    bool showLabel{true};
    std::uint16_t figure{0};   // figura di Draw / Draw Spec / Transform (Select Figure)
    std::int16_t z{0};         // ordine di disegno (to the front / to the back)
    std::uint8_t fmt{0xFF};    // Number Format della misura incollata (0xFF = quello delle Option)
    std::uint16_t seq{0};      // numero @n della misura incollata (Expression)
    // ---- cache di esecuzione (non salvata, non confrontata)
    Shape g;
    std::shared_ptr<FunctionCache> fn;
    std::shared_ptr<const LocusCache> locus;    // v1.25.0: rifatta (mai modificata) a ogni ricalcolo
    bool sameData(const Object& o) const noexcept;
};

// ---- misure (casella di misura, 14-37...14-52) ----------------------------------------
enum class MType : std::uint8_t {
    Coordinates = 0, Distance, Slope, Direction, Equation, Components, Radius, Circumference, Area, Perimeter,
    Angle, Supplementary, Incidence, Tangency, Congruence, RotationAngle, DilationScale, Label, Expression,
    // v1.25.0 (GA-25...GA-67): geometria analitica del piano; una misura ha al piu' 4 operandi
    LineDistance, Position, Intersections, Midpoint, ImplicitEq, Bisector, Centroid, Circumcenter, Incenter, Orthocenter,
    Circumradius, Inradius, TriangleType, Collinear, Concyclic, Center, GeneralEq, Power, CenterDistance, PencilParam,
    PencilCenter, PencilThrough,
    // v1.25.0 parti 6-8 (GA-68, GA-74, GA-80): coniche e luoghi; Equation (canonica), GeneralEq, Center,
    // Area (ellisse), Incidence, Position e Intersections valgono anche per coniche e luoghi
    ConicType, Vertices, Foci, Directrices, Axes, SemiAxisA, SemiAxisB, Eccentricity, Asymptotes, ConicParam, Count
};
struct State;
constexpr std::size_t MaxMeasureOps = 4;
const char* mtypeName(MType t) noexcept;            // nome della casella ("Coordinate", "Lunghezza"...)
bool lockable(MType t) noexcept;
bool yesNoType(MType t) noexcept;                   // Si'/No (incidenza, tangenza, allineati...)
bool textType(MType t) noexcept;                    // solo testo: niente @n ne' colonna della tabella
bool pairType(MType t) noexcept;                    // due numeri (x, y)
bool writable(MType t) noexcept;                    // si scrive un valore nella casella (M18)
std::string unitText(const State& s, MType t);      // " cm", " cm²" secondo la Length Unit
struct MSpec {
    MType type{MType::Coordinates};
    std::vector<Id> ops;
    bool operator==(const MSpec& o) const noexcept { return type == o.type && ops == o.ops; }
};
struct Measurement {
    bool ok{false};            // definita
    int count{0};              // numeri: 0 (solo testo), 1 o 2
    double v[2]{};             // nell'unita' delle Option (angoli in gradi o radianti)
    bool yesNo{false}, yes{false};
    std::string text;          // equazione, etichetta, espressione
};
struct Lock {
    MSpec m;
    double v[2]{};             // valore canonico (angoli in radianti)
    double aux{0};             // tangenza tra circonferenze: 0 esterna, 1 interna
    bool operator==(const Lock& o) const noexcept { return m == o.m && v[0] == o.v[0] && v[1] == o.v[1] && aux == o.aux; }
};

// ---- animazioni (14-55...14-66) -------------------------------------------------------
struct Animation {
    Id point{NoId}, path{NoId};
    std::uint8_t steps{20};
    double t0{0}, t1{1};
    std::uint16_t times{0};    // Go (repeat): 0 = finche' AC
    bool operator==(const Animation& o) const noexcept {
        return point == o.point && path == o.path && steps == o.steps && t0 == o.t0 && t1 == o.t1 && times == o.times;
    }
};
struct TableColumn {
    MSpec m;
    std::uint8_t comp{0};      // componente (coordinate, componenti: 0 = x, 1 = y)
    std::string name;
    bool operator==(const TableColumn& o) const noexcept { return m == o.m && comp == o.comp && name == o.name; }
};

// ---- opzioni (File > Option, SET UP) e vista -------------------------------------------
// Number Format: 0..9 Fix0..Fix9, 10..19 Sci1..Sci10, 20 Norm.
constexpr std::uint8_t FmtFix0 = 0, FmtSci1 = 10, FmtNorm = 20, FmtDefault = 2;
enum class Grid : std::uint8_t { Off = 0, On, Line };
enum class Axes : std::uint8_t { Off = 0, On, Scale };
constexpr std::uint8_t LengthUnitCount = 9;          // Off, mm, cm, m, km, inch, feet, yard, mile
const char* lengthUnitName(std::uint8_t u) noexcept;
struct Options {
    std::uint8_t numFormat{FmtDefault};
    std::uint8_t angle{0};                           // 0 Deg, 1 Rad
    std::uint8_t lengthUnit{0};
    Grid grid{Grid::Off};
    double gridSpace{1};                             // 0.01 ... 1000
    Axes axes{Axes::On};
    bool operator==(const Options& o) const noexcept {
        return numFormat == o.numFormat && angle == o.angle && lengthUnit == o.lengthUnit && grid == o.grid && gridSpace == o.gridSpace && axes == o.axes;
    }
};
struct View {
    double cx{0}, cy{0};                             // centro della finestra
    double scale{24};                                // pixel per unita' (uguale in x e in y)
    bool operator==(const View& o) const noexcept { return cx == o.cx && cy == o.cy && scale == o.scale; }
};
constexpr double MinScale = 1e-4, MaxScale = 1e6;

struct State {
    std::vector<Object> objects;                     // in ordine di id (topologico)
    std::vector<Lock> locks;
    std::vector<Animation> animations;
    std::vector<Id> traced;
    std::vector<TableColumn> columns;
    std::vector<double> table;                       // righe x colonne (riga per riga)
    std::uint16_t tableRows{0};
    View view;
    Options options;
    std::string file;                                // .pcgeo aperto ("" = nessuno)
    std::string background;                          // immagine di sfondo (.pcpict, "" = nessuna)
    std::uint8_t fade{0};                            // Fade I/O: 0..100 %
    Id nextId{1};
    std::uint16_t nextFigure{1}, nextLabel{0}, nextSeq{1};
    bool operator==(const State& o) const noexcept;
};

// ---- oggetti e grafo ---------------------------------------------------------------
int indexOf(const State& s, Id id) noexcept;       // -1 se non c'e' (ricerca binaria: ordine di id)
const Object* find(const State& s, Id id) noexcept;
Object* find(State& s, Id id) noexcept;
bool defined(const State& s, Id id) noexcept;
bool isLineLike(Kind k) noexcept;                   // Segment, Line, Ray, Vector
bool isCurve(Kind k) noexcept;                      // linee, Circle, Arc, Function, Conic (v1.25.0)
// Ricalcolo: tutto, oppure solo gli oggetti cambiati e i loro discendenti. Restituisce
// il numero di oggetti valutati (C09).
std::size_t recompute(State& s);
std::size_t recompute(State& s, const std::vector<Id>& changed);
bool isAncestor(const State& s, Id ancestor, Id id);
std::vector<Id> descendants(const State& s, const std::vector<Id>& ids);   // ids compresi
std::string validate(const State& s, const Object& o);                      // "" se la definizione e' coerente
std::string nextPointLabel(State& s);                // A..Z, A1..Z1...
std::string shortName(const State& s, Id id);         // etichetta, o i vertici ("AB", "ABC") delle figure

// ---- Draw / Draw Spec (14-11...14-18) --------------------------------------------------
Id addPoint(State& s, double x, double y);                       // punto libero
Id addPointOn(State& s, Id curve, double x, double y);            // punto legato a una curva (D01)
Id addLine(State& s, Kind kind, Id a, Id b);                     // Segment, Line, Ray, Vector
Id addCircle(State& s, Id center, Id through);
Id addArc(State& s, Id center, Id start, double ex, double ey);   // crea anche il punto finale (ArcEnd)
Id addSemicircle(State& s, Id a, Id b);
Id addArc3(State& s, Id a, Id m, Id b);
// Poligono: lati e (se chiuso) l'oggetto poligono della stessa figura; restituisce il
// poligono (chiuso) o l'ultimo lato (spezzata aperta).
Id addPolygon(State& s, const std::vector<Id>& vertices, bool closed);
enum class Spec : std::uint8_t { Triangle, Isosceles, Rectangle, Square, Ngon };
// Figura dal riquadro (x0, y0)-(x1, y1); `fit` e' la finestra visibile per i riquadri troppo piccoli (D17).
struct Box { double x0{0}, y0{0}, x1{0}, y1{0}; };
Id addSpec(State& s, Spec spec, Box box, Box fit, int n = 0);
Id addFunction(State& s, const std::string& expression);
// v1.34.0 (CA-65): k0x²+k1xy+k2y²+k3x+k4y+k5=0 della retta (o della retta di un segmento), della
// circonferenza (o di un arco), della conica o del luogo riconosciuto. Interi primi tra loro se si puo'.
bool equationOf(const State& s, Id id, double k[6]);
Id addText(State& s, double x, double y, const std::string& text);
Id addMeasureText(State& s, const MSpec& m, double x, double y);   // Paste (M20) e Attached Angle (C08)
Id addExpression(State& s, double x, double y, const std::string& formula);  // O03
// ---- Draw > Analytic (v1.25.0, GA-16...GA-21) -------------------------------------------
// Equazioni lette con l'analizzatore unico (geometry_analytic.hpp): Syntax ERROR del
// motore o Math ERROR, e nulla si crea.
Id addLineEquation(State& s, const std::string& equation);         // Def::LineEq
Id addCircleEquation(State& s, const std::string& equation);       // Def::CircleEq
Id addLineSlope(State& s, Id point, double m, bool vertical);      // Def::PointSlope
Id addCircle3(State& s, Id a, Id b, Id c);                         // Def::Circumcircle per tre punti
Id addCircle3(State& s, const double xy[6]);                       // crea i tre punti liberi e la circonferenza
bool evalFunction(const State& s, const Object& f, double x, double& y);
void setFunction(State& s, Id f, const std::string& expression);
// ---- Draw > Conic (v1.25.0, GA-72; geometry_conic.cpp) ------------------------------------
// FocusDirectrix {fuoco, direttrice}; VertexFocus {vertice, fuoco}; EllipseFoci e HyperbolaFoci
// {F1, F2, P}; FivePoints {cinque punti}. La conica resta legata ai genitori; indefinita alla
// creazione: Math ERROR e nulla si crea.
enum class ConicBy : std::uint8_t { FocusDirectrix, VertexFocus, EllipseFoci, HyperbolaFoci, FivePoints };
Id addConic(State& s, ConicBy by, const std::vector<Id>& selection);
// Equazione canonica o generale A x² + B xy + C y² + D x + E y + F = 0 (anche ruotata e
// traslata) letta con l'analizzatore unico: Syntax ERROR, o Math ERROR se degenere/immaginaria.
Id addConicEquation(State& s, const std::string& equation);
constexpr std::size_t LocusSamples = 241;           // campioni di un luogo (parametro uniforme)
// Conica definita (forma canonica); false se l'oggetto non e' una conica definita.
bool conicOf(const Object& o, conicmath::Canonical& out) noexcept;
// Campioni del luogo (NaN dove il punto dipendente e' indefinito) e riconoscimento (GA-80).
std::size_t locusSamples(const Object& o, const conicmath::Pt*& pts) noexcept;
bool locusFit(const Object& o, conicmath::Fit& out) noexcept;
// Intervallo del parametro del punto motore sul suo percorso (luoghi, GA-79).
bool locusRange(const State& s, Id motor, double& t0, double& t1) noexcept;

// ---- Construct (14-22...14-26) ---------------------------------------------------------
enum class Construct : std::uint8_t {
    PerpBisector, Perpendicular, Midpoint, Intersection, AngleBisector, Parallel, Tangent, AttachedAngle,
    // v1.25.0: scheda Triangle (tre punti, o un triangolo; Altitude e Median: il vertice e il lato
    // opposto, tre punti con il vertice per primo, o il triangolo e un suo vertice)
    Centroid, Circumcenter, Circumcircle, Incenter, Incircle, Orthocenter, Altitude, Median, EulerLine,
    // v1.25.0: scheda Analytic (k: rapporto AP/PB, parametro dei fasci)
    NinePoint, Foot, RatioPoint, TangentsFrom, RadicalAxis, CommonTangents, PencilProper, PencilImproper, PencilCircles,
    // v1.25.0 parti 6-7: scheda Conic (una conica; Locus: il punto motore legato a un percorso e il
    // punto dipendente). Tangent, TangentsFrom e Intersection accettano anche le coniche.
    ConicFoci, ConicVertices, ConicCenter, ConicAxes, ConicDirectrices, ConicAsymptotes, Locus
};
// Selezione nell'ordine in cui e' stata fatta; (x, y) e' il puntatore (Tangent, Attached Angle).
// Una costruzione nuova con il risultato indefinito alla creazione e' un Math ERROR (nulla si
// crea); Tangents e Common Tangents nascono se almeno una retta e' definita (D4).
std::vector<Id> construct(State& s, Construct c, const std::vector<Id>& selection, double x = 0, double y = 0, double k = 1);

// ---- Transform (14-26...14-29) ---------------------------------------------------------
enum class TType : std::uint8_t { Reflection, Translation, TransVec, Rotation, Dilation, Symmetry };
// ref: asse, vettore o centro; p0, p1: dx, dy / angolo nell'unita' delle Option / k.
// Restituisce gli oggetti immagine (punti e figure), legati all'originale.
std::vector<Id> transform(State& s, TType t, const std::vector<Id>& selection, Id ref, double p0 = 0, double p1 = 0);

// ---- Edit ------------------------------------------------------------------------------
std::size_t remove(State& s, const std::vector<Id>& ids);           // con i discendenti (E05)
std::vector<Id> figureOf(const State& s, const std::vector<Id>& ids); // Select Figure (E04)
void clearConstraints(State& s);                                     // Clr Constraint (O05)
void toFront(State& s, const std::vector<Id>& ids);
void toBack(State& s, const std::vector<Id>& ids);
void textsToFront(State& s);                                         // All TEXT
// Spostamento: i punti liberi della selezione (o il grado di liberta' di un vertice
// vincolato) e poi i blocchi. false: nulla si e' mosso (lo stato e' quello di prima).
bool movable(const State& s, Id point) noexcept;
bool dragPoint(State& s, Id point, double x, double y);
bool translate(State& s, const std::vector<Id>& selection, double dx, double dy);
std::vector<Id> freePoints(const State& s, const std::vector<Id>& selection);

// ---- selezione col puntatore ----------------------------------------------------------
// Oggetto piu' vicino a (x, y) entro tol (punti prima delle curve, curve prima
// dell'interno dei poligoni); i testi li prova il controller (conosce il font).
Id hitTest(const State& s, double x, double y, double tol, bool pointsOnly = false);
Id hitCurve(const State& s, double x, double y, double tol);       // solo curve (Point su un oggetto)
bool project(const State& s, Id curve, double x, double y, double& t, double& px, double& py);
bool curvePoint(const State& s, Id curve, double t, double& x, double& y);   // punto della curva al parametro t

// ---- misure, blocchi, valori ------------------------------------------------------------
std::vector<MSpec> available(const State& s, const std::vector<Id>& selection);
Measurement measure(const State& s, const MSpec& m);
std::string formatNumber(double v, std::uint8_t fmt);
std::string measureValueText(const State& s, const MSpec& m, std::uint8_t fmt);   // "5.00", "(1.00, 2.00)", "Si'"
std::string measureText(const State& s, const Object& pasted);                     // "AB=5.00 cm"
bool isLocked(const State& s, const MSpec& m) noexcept;
// Scrive un valore (M18): cambia la figura con lo spostamento minimo e blocca la misura
// (Label ed Expression: rinomina / formula; RotationAngle/DilationScale: parametro).
void setValue(State& s, const MSpec& m, double v0, double v1 = 0, const std::string& text = {});
void lock(State& s, const MSpec& m);                                   // blocca il valore attuale (Si'/No: forza Si')
// Le stesse operazioni a passi (controller): prepareValue/prepareLock controllano il
// valore e preparano il blocco, putLock lo inserisce senza risolvere; poi SolveTask
// (con AC) e, se fallisce, lo stato di prima. setValue = prepareValue + putLock + solve.
Lock prepareValue(const State& s, const MSpec& m, double v0, double v1 = 0);
Lock prepareLock(const State& s, const MSpec& m);
void putLock(State& s, const Lock& l);
void unlock(State& s, const MSpec& m);
double residual(const State& s, const Lock& l, std::size_t i) noexcept;
std::size_t residualCount(const Lock& l) noexcept;
// v1.36.0 (guida 3.60, 14-46): la prima lunghezza scritta (segmento, vettore, lato, circonferenza,
// arco) ridimensiona tutta la costruzione e la vista: sullo schermo la figura resta uguale.
// Restituisce il fattore, 1 se non si ridimensiona: c'e' gia' un blocco che dipende dalla scala,
// oppure un'equazione scritta (funzione, retta, circonferenza, conica, fasci) che cambierebbe.
double resizeFirst(State& s, const MSpec& m, double value);

// Risolutore dei blocchi (§4.3): proiezione di Gauss-Newton a norma minima pesata.
// Un'unita' di lavoro = un ricalcolo del grafo. AC (cancelled) rimette lo stato iniziale.
class SolveTask final : public step::Task {
public:
    SolveTask(State& s, std::vector<Id> pinned);
    bool step(step::Budget& budget) override;
    void cancelled() override;
    bool ok() const noexcept { return ok_; }
    bool failed() const noexcept { return failed_; }
    std::size_t total() const override { return 60; }
    std::size_t done() const override { return iter_; }
    std::size_t variables() const noexcept { return vars_.size(); }
private:
    struct Var { std::size_t obj, k; double weight; };
    double eval(std::vector<double>& r);
    void setVar(std::size_t j, double v);
    State& s_;
    std::vector<Var> vars_;
    std::vector<double> start_;
    std::size_t iter_{0};
    bool ok_{false}, failed_{false};
};
bool solve(State& s, const std::vector<Id>& pinned);                   // senza budget

// ---- Formule (v1.25.0, GA-69...GA-71; geometry_formula.cpp) -----------------------------
struct Formula {
    std::string title;                 // "Distanza tra due punti"
    std::vector<std::string> lines;    // formula generale, dati sostituiti, risultato
};
// Formula della misura con i numeri sostituiti (Number Format) e il risultato: esatto
// (frazioni, radicali, multipli di π) se i dati sono razionali con denominatore <= 10000
// e il motore esatto lo rappresenta, altrimenti decimale. Indefinita: "Undefined".
Formula formulaOf(const State& s, const MSpec& m);
// Indice delle formule (File > Key Help > F6 FORMUL), in sola lettura.
constexpr int FormulaPages = 7;           // v1.25.0 parti 6-7: Parabola, Ellisse e iperbole, Coniche e luoghi
Formula formulaIndex(int page);

// ---- animazioni -------------------------------------------------------------------
// v1.25.0 (GA-34): point == path == un oggetto di un fascio anima il suo k (t0 = -3, t1 = 3).
void addAnimation(State& s, Id point, Id path, bool replace);         // A01, A02
void setTrace(State& s, const std::vector<Id>& points);               // A03
bool pathPoint(const State& s, const Animation& a, double t, double& x, double& y);
void addTableColumn(State& s, const MSpec& m);                        // A07
// Edit Animation (A04): Steps 2-100, t0/t1 -10...10 (funzioni: x), Times 0-9999 (0 = senza fine).
void setAnimation(State& s, std::size_t index, int steps, double t0, double t1, int times);
void removeAnimation(State& s, std::size_t index);                     // DELETE di una riga
void removeColumn(State& s, std::size_t column);                       // tabella > DELETE (A11)
void clearTable(State& s);                                             // DEL-ALL
constexpr double NoValue = 1e300;                                      // cella indefinita della tabella
class AnimationTask final : public step::Task {
public:
    // repeat: Go (repeat); draw: false per calcolare solo la tabella (Display Table).
    AnimationTask(State& s, bool repeat, bool recordTable);
    bool step(step::Budget& budget) override;    // un'unita' = un fotogramma
    void cancelled() override;
    std::size_t total() const override { return frames_; }
    std::size_t done() const override { return frame_; }
    std::size_t frames() const noexcept { return frames_; }
    std::size_t cycle() const noexcept { return cycle_; }
    const std::vector<std::vector<double>>& traces() const noexcept { return traces_; }   // x, y per punto con traccia
private:
    void apply(std::size_t frame);
    void restore();
    State& s_;
    bool repeat_, record_;
    std::size_t frames_{0}, frame_{0}, cycle_{0}, cycles_{1};
    std::vector<std::pair<std::size_t, std::vector<double>>> saved_;
    std::vector<std::vector<double>> traces_;
    bool restored_{false};
};

// ---- vista ---------------------------------------------------------------------------
void toScreen(const View& v, int w, int h, double x, double y, double& sx, double& sy) noexcept;
void toPlane(const View& v, int w, int h, double sx, double sy, double& x, double& y) noexcept;
void zoom(View& v, double factor) noexcept;
void zoomBox(View& v, int w, int h, double x0, double y0, double x1, double y1) noexcept;
bool fit(State& s, int w, int h);                // Zoom to Fit (V06): false se nulla da inquadrare
void setWindow(View& v, int w, double xmin, double xmax, double ymid);   // V-Window (V09)

// ---- stato, sezione 0x0110 e file .pcgeo -------------------------------------------------
// v1.25.0: versione 3 (definizioni 32-64, Conic e Locus, misure 19-40 con 1-4 operandi, animazioni di k).
// Si scrive la versione minima che rappresenta lo stato (D9): 2 senza nulla di nuovo.
constexpr std::uint8_t FormatVersion = 3;
std::uint8_t requiredVersion(const State& s) noexcept;
void reset(State& s);
void encode(const State& s, std::vector<std::uint8_t>& out);
bool decode(State& s, const std::uint8_t* data, std::size_t size);       // v1 (migrata), v2 e v3
std::vector<std::uint8_t> encodeFile(const State& s);
bool decodeFile(const std::uint8_t* data, std::size_t size, State& out); // v1 (migrata), v2 e v3; out.file resta
} // namespace fx::geo
