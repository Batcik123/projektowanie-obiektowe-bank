"""Generuje diagramy UML w formacie draw.io (diagrams.net).

Uruchomienie z folderu diagramy:  python generate_diagrams.py
Pliki .drawio można potem otworzyć i poprawiać ręcznie na https://app.diagrams.net.
"""

from html import escape as html_escape
from xml.sax.saxutils import quoteattr

LINE_HEIGHT = 17


class Diagram:
    def __init__(self, name: str, width: int, height: int) -> None:
        self.name = name
        self.width = width
        self.height = height
        self.cells: list[str] = []
        self.next_id = 2
        self.geometry: dict[str, tuple[int, int, int, int]] = {}
        self.routes: list[tuple[str, str, list[tuple[float, float]]]] = []  # do sprawdzania przecięć

    def _id(self) -> str:
        self.next_id += 1
        return f"n{self.next_id}"

    def vertex(self, value: str, style: str, x: int, y: int, w: int, h: int) -> str:
        cell_id = self._id()
        self.cells.append(
            f'<mxCell id="{cell_id}" value={quoteattr(value)} style="{style}" vertex="1" parent="1">'
            f'<mxGeometry x="{x}" y="{y}" width="{w}" height="{h}" as="geometry"/></mxCell>'
        )
        self.geometry[cell_id] = (x, y, w, h)
        return cell_id

    def edge(self, source: str, target: str, style: str, label: str = "") -> None:
        self.cells.append(
            f'<mxCell id="{self._id()}" value={quoteattr(label)} style="{style}" edge="1" '
            f'parent="1" source="{source}" target="{target}">'
            f'<mxGeometry relative="1" as="geometry"/></mxCell>'
        )

    def route(
        self,
        source: str,
        target: str,
        style: str,
        start: tuple[float, float],
        end: tuple[float, float],
        points: tuple[tuple[float, float], ...] = (),
        label: str = "",
        label_pos: float = 0.0,
    ) -> None:
        """Krawędź o ustalonym przebiegu: start i end to punkty na brzegach klas,
        points to punkty załamania (współrzędne bezwzględne). Bez automatycznego
        prowadzenia linii przez draw.io, więc linie nie przechodzą przez klasy.
        label_pos: położenie etykiety wzdłuż linii, od -1 (początek) do 1 (koniec)."""
        sx, sy, sw, sh = self.geometry[source]
        tx, ty, tw, th = self.geometry[target]
        anchors = (
            f"exitX={(start[0] - sx) / sw:.4f};exitY={(start[1] - sy) / sh:.4f};exitDx=0;exitDy=0;"
            f"entryX={(end[0] - tx) / tw:.4f};entryY={(end[1] - ty) / th:.4f};entryDx=0;entryDy=0;"
        )
        array = "".join(f'<mxPoint x="{x}" y="{y}"/>' for x, y in points)
        array = f'<Array as="points">{array}</Array>' if points else ""
        self.cells.append(
            f'<mxCell id="{self._id()}" value={quoteattr(label)} style="{style}{anchors}" edge="1" '
            f'parent="1" source="{source}" target="{target}">'
            f'<mxGeometry x="{label_pos}" relative="1" as="geometry">{array}</mxGeometry></mxCell>'
        )
        self.routes.append((source, target, [start, *points, end]))

    def xml(self) -> str:
        body = "\n".join(self.cells)
        return (
            f'<mxGraphModel dx="1200" dy="900" grid="1" gridSize="10" guides="1" tooltips="1" '
            f'connect="1" arrows="1" fold="1" page="1" pageScale="1" pageWidth="{self.width}" '
            f'pageHeight="{self.height}" math="0" shadow="0"><root><mxCell id="0"/>'
            f'<mxCell id="1" parent="0"/>\n{body}\n</root></mxGraphModel>'
        )


def save(path: str, *diagrams: Diagram) -> None:
    pages = "".join(
        f'<diagram id="d{i}" name={quoteattr(d.name)}>{d.xml()}</diagram>'
        for i, d in enumerate(diagrams)
    )
    with open(path, "w", encoding="utf-8") as file:
        file.write(f'<mxfile host="app.diagrams.net">{pages}</mxfile>\n')


# --------------------------------------------------------------------------- klasy

CLASS_STYLE = (
    "verticalAlign=top;align=left;overflow=fill;fontSize=11;fontFamily=Helvetica;"
    "html=1;whiteSpace=wrap;fillColor={fill};strokeColor=#333333;"
)
# Bez edgeStyle: linia biegnie prosto przez podane punkty załamania.
LINE = "html=1;rounded=0;fontSize=10;labelBackgroundColor=default;"
INHERIT = LINE + "endArrow=block;endFill=0;endSize=12;"
COMPOSE = LINE + "startArrow=diamondThin;startFill=1;startSize=14;endArrow=open;endFill=0;"
AGGREGATE = LINE + "startArrow=diamondThin;startFill=0;startSize=14;endArrow=open;endFill=0;"
ASSOC = LINE + "endArrow=open;endFill=0;"
DEPEND = LINE + "endArrow=open;endFill=0;dashed=1;"

ABSTRACT_FILL = "#fff2cc"
CONCRETE_FILL = "#dae8fc"
DATA_FILL = "#d5e8d4"
OTHER_FILL = "#f5f5f5"


def uml_class(
    d: Diagram,
    name: str,
    x: int,
    y: int,
    w: int,
    attributes: list[str],
    methods: list[str],
    stereotype: str = "",
    abstract: bool = False,
    fill: str = CONCRETE_FILL,
) -> str:
    title = f"<i>{html_escape(name)}</i>" if abstract else html_escape(name)
    header = ""
    if stereotype:
        header += f"&lt;&lt;{html_escape(stereotype)}&gt;&gt;<br>"
    header += f"<b>{title}</b>"
    parts = [f'<p style="margin:0px;margin-top:4px;text-align:center;">{header}</p>']
    for section in (attributes, methods):
        parts.append('<hr size="1" style="border-style:solid;">')
        lines = "<br>".join(_member(m) for m in section) or "&nbsp;"
        parts.append(f'<p style="margin:0px;margin-left:4px;">{lines}</p>')
    rows = len(attributes) + len(methods) + (2 if stereotype else 1)
    height = 22 + LINE_HEIGHT * max(rows, 2) + (LINE_HEIGHT if not attributes else 0)
    height += LINE_HEIGHT if not methods else 0
    return d.vertex("".join(parts), CLASS_STYLE.format(fill=fill), x, y, w, height)


def _member(text: str) -> str:
    """Metoda abstrakcyjna oznaczona {abstract} jest pisana kursywą."""
    if text.endswith("{abstract}"):
        return f"<i>{html_escape(text)}</i>"
    return html_escape(text)


def class_diagram() -> Diagram:
    d = Diagram("Diagram klas", 2360, 1400)

    # Punkty na brzegach klas (współrzędne bezwzględne).
    def top(cell: str, fx: float = 0.5) -> tuple[float, float]:
        x, y, w, _ = d.geometry[cell]
        return (x + w * fx, y)

    def bottom(cell: str, fx: float = 0.5) -> tuple[float, float]:
        x, y, w, h = d.geometry[cell]
        return (x + w * fx, y + h)

    def left(cell: str, y: float) -> tuple[float, float]:
        return (d.geometry[cell][0], y)

    def right(cell: str, y: float) -> tuple[float, float]:
        x, _, w, _ = d.geometry[cell]
        return (x + w, y)

    # --- Górny rząd: interfejs, system i klasy pomocnicze ---

    console = uml_class(d, "ConsoleApp", 40, 40, 300, [
        "- _system: BankSystem",
        "- _customer: Customer | None",
    ], [
        "+ run(): None",
        "- _run_menu(header, options, exit_label)",
        "- _send(transfer: Transfer): None",
        "- _choose(items: list[T], describe): T",
    ], fill=OTHER_FILL)

    system = uml_class(d, "BankSystem", 420, 40, 400, [
        "- _banks: Repository[Bank]",
        "- _customers: Repository[Customer]",
        "- _instruments: Repository[Instrument]",
        "- _instrument_symbols: set[str]",
        "- _cyclic_transfers: Repository[CyclicTransfer]",
        "- _pending: list[PendingDelivery]",
        "- _day: int",
    ], [
        "+ __enter__() / __exit__() / __del__()",
        "+ close(): None",
        "+ add_bank(name): Bank",
        "+ add_customer(first, last, bank): Customer",
        "+ get_customer(customer_id: int): Customer",
        "+ get_customer(text: str): Customer",
        "+ add_instrument(instrument: Instrument): None",
        "+ get_accounts(bank: Bank): list[BankAccount]",
        "+ get_accounts(customer: Customer): list[BankAccount]",
        "+ execute_transfer(transfer: Transfer): Money",
        "+ add_cyclic_transfer(src, dst, amount, days): CyclicTransfer",
        "+ next_day(): list[str]",
    ])

    repository = uml_class(d, "Repository<T>", 900, 40, 280, [
        "- _items: list[T]",
    ], [
        "+ add(item: T): None",
        "+ remove(item: T): None",
        "+ get_all(): list[T]",
        "+ find(condition: Callable[[T], bool]): list[T]",
        "+ __len__(): int",
        "+ __iter__(): Iterator[T]",
    ], stereotype="Generic[T]", fill=OTHER_FILL)

    money = uml_class(d, "Money", 1240, 40, 300, [
        "- _grosze: int  {>= 0}",
    ], [
        "+ parse(text: str): Money  {classmethod}",
        "+ is_zero(): bool",
        "+ __add__ / __sub__(other: Money): Money",
        "+ __mul__ / __floordiv__(n: int): Money",
        "+ __eq__ / __lt__ / __le__(other: Money): bool",
        "+ __str__(): str",
    ], fill=DATA_FILL)

    bank_error = uml_class(d, "BankError", 1580, 40, 200, [], [], stereotype="exception", fill=OTHER_FILL)
    funds_error = uml_class(d, "InsufficientFundsError", 1840, 40, 220, [], [], stereotype="exception",
                            fill=OTHER_FILL)

    # --- Środkowy rząd: bank, klient, rachunek, przelewy ---

    bank = uml_class(d, "Bank", 40, 470, 300, [
        "- _name: str",
        "- _customers: Repository[Customer]",
    ], [
        "+ add_customer(customer): None",
        "+ get_accounts(): list[BankAccount]",
    ])

    customer = uml_class(d, "Customer", 420, 470, 400, [
        "- _id: int",
        "- _first_name: str",
        "- _last_name: str",
        "- _bank: Bank",
        "- _accounts: list[BankAccount]",
    ], [
        "+ full_name: str  {property}",
        "+ accounts: list[BankAccount]  {property, kopia}",
        "+ open_personal_account(): PersonalAccount",
        "+ open_savings_account(): SavingsAccount",
        "+ open_business_account(fee_policy): BusinessAccount",
        "+ open_investment_account(): InvestmentAccount",
    ])

    account = uml_class(d, "BankAccount", 420, 730, 400, [
        "- _number: str",
        "- _owner: Customer",
        "- _fee_policy: FeePolicy",
        "- __balance: Money",
        "- _history: Repository[Transaction]",
    ], [
        "+ balance: Money  {property, tylko odczyt}",
        "+ type_name: str  {abstract}",
        "+ calculate_fee(amount: Money): Money",
        "+ deposit(day, amount, description): None",
        "+ withdraw(day, amount, description, extra_fee): Money",
        "+ end_of_month(day): None",
        "+ find_transactions(condition): list[Transaction]",
        "+ get_history_by_amount(): list[Transaction]",
    ], stereotype="ABC", abstract=True, fill=ABSTRACT_FILL)

    fee_policy = uml_class(d, "FeePolicy", 920, 860, 280, [], [
        "+ calculate_fee(amount: Money): Money {abstract}",
    ], stereotype="ABC / strategia", abstract=True, fill=ABSTRACT_FILL)

    transaction = uml_class(d, "Transaction", 1260, 730, 260, [
        "+ day: int",
        "+ kind: TransactionType",
        "+ amount: Money",
        "+ description: str",
    ], [
        "+ is_income: bool  {property}",
    ], stereotype="dataclass(frozen)", fill=DATA_FILL)
    tx_type = uml_class(d, "TransactionType", 1290, 920, 200, [
        "DEPOSIT", "WITHDRAWAL", "FEE",
    ], [], stereotype="enum", fill=DATA_FILL)

    transfer = uml_class(d, "Transfer", 1600, 470, 330, [
        "- _source: BankAccount",
        "- _target: BankAccount",
        "- _amount: Money",
    ], [
        "+ name: str  {abstract}",
        "+ extra_fee(): Money",
        "+ delivery_delay(): int",
        "+ charge_sender(day): Money",
        "+ deliver(day): None",
    ], stereotype="ABC", abstract=True, fill=ABSTRACT_FILL)
    cyclic = uml_class(d, "CyclicTransfer", 2010, 470, 260, [
        "- _transfer: Transfer",
        "- _interval_days: int",
        "- _next_day: int",
    ], [
        "+ is_due(day): bool",
        "+ schedule_next(): None",
    ])
    pending = uml_class(d, "PendingDelivery", 2010, 640, 260, [
        "+ transfer: Transfer",
        "+ day: int",
    ], [], stereotype="dataclass(frozen)", fill=DATA_FILL)
    internal = uml_class(d, "InternalTransfer", 1580, 860, 210, [], [
        "+ __init__(...)  {ten sam bank}", "+ name: str"])
    external = uml_class(d, "ExternalTransfer", 1810, 860, 210, [], [
        "+ __init__(...)  {inny bank}", "+ name: str", "+ delivery_delay(): int  {1}"])
    instant = uml_class(d, "InstantTransfer", 2040, 860, 200, [], [
        "+ name: str", "+ extra_fee(): Money  {5 zł}"])

    # --- Dolny rząd: podklasy rachunków i opłat, instrument ---

    personal = uml_class(d, "PersonalAccount", 40, 1130, 190, [], ["+ type_name: str"])
    savings = uml_class(d, "SavingsAccount", 250, 1130, 210, [], ["+ type_name: str", "+ end_of_month(day): None"])
    business = uml_class(d, "BusinessAccount", 480, 1130, 190, [], ["+ type_name: str", "+ __str__(): str"])
    investment = uml_class(d, "InvestmentAccount", 690, 1130, 300, [
        "- _portfolio: dict[Instrument, int]",
    ], [
        "+ type_name: str",
        "+ buy(day, instrument, quantity): None",
        "+ sell(day, instrument, quantity): None",
        "+ get_portfolio_value(): Money",
    ])
    no_fee = uml_class(d, "NoFee", 1040, 1130, 150, [], ["+ calculate_fee(amount)"])
    fixed_fee = uml_class(d, "FixedFee", 1210, 1130, 170, ["- _fee: Money"], ["+ calculate_fee(amount)"])
    percent_fee = uml_class(d, "PercentFee", 1400, 1130, 170, ["- _percent: int"], ["+ calculate_fee(amount)"])
    instrument = uml_class(d, "Instrument", 1660, 1130, 260, [
        "- _symbol: str",
        "- _name: str",
        "- _price: Money",
    ], [
        "+ price: Money  {property, setter}",
    ])

    # --- Dziedziczenie: drzewo ze wspólnym grotem ---

    def inheritance_tree(parent: str, children: list[str], trunk_y: float) -> None:
        end = bottom(parent)
        for child in children:
            start = top(child)
            d.route(child, parent, INHERIT, start, end, ((start[0], trunk_y), (end[0], trunk_y)))

    inheritance_tree(account, [personal, savings, business, investment], 1080)
    inheritance_tree(fee_policy, [no_fee, fixed_fee, percent_fee], 1080)
    inheritance_tree(transfer, [internal, external, instant], 810)
    d.route(funds_error, bank_error, INHERIT, left(funds_error, 85), right(bank_error, 85))

    # --- Powiązania ---

    d.route(console, system, ASSOC, right(console, 110), left(system, 110), label="używa")
    d.route(system, repository, DEPEND, right(system, 110), left(repository, 110), label="«use»")
    d.route(bank, customer, AGGREGATE, right(bank, 520), left(customer, 520), label="0..*", label_pos=0.5)
    d.route(system, customer, COMPOSE, bottom(system), top(customer), label="0..*", label_pos=0.5)
    d.route(system, bank, COMPOSE, left(system, 380), top(bank), ((190, 380),),
            label="0..*", label_pos=0.7)
    # Klient posiada rachunki (kompozycja), a rachunek zna właściciela: dwie osobne linie.
    d.route(customer, account, COMPOSE, bottom(customer, 0.3), top(account, 0.3),
            label="1..*", label_pos=0.4)
    d.route(account, customer, ASSOC, top(account, 0.75), bottom(customer, 0.75),
            label="owner", label_pos=0)
    d.route(account, transaction, COMPOSE, right(account, 760), left(transaction, 760),
            label="historia 0..*", label_pos=0.6)
    d.route(account, fee_policy, COMPOSE, right(account, 900), left(fee_policy, 900),
            label="1", label_pos=0.6)
    d.route(transaction, tx_type, ASSOC, bottom(transaction), top(tx_type), label="kind")
    d.route(transfer, account, ASSOC, left(transfer, 640), right(account, 990),
            ((880, 640), (880, 990)), label="source, target", label_pos=-0.6)
    d.route(cyclic, transfer, COMPOSE, left(cyclic, 520), right(transfer, 520), label="1")
    d.route(pending, transfer, ASSOC, left(pending, 690), right(transfer, 630),
            ((1970, 690), (1970, 630)), label="1", label_pos=0.6)
    d.route(investment, instrument, ASSOC, bottom(investment), bottom(instrument),
            ((840, 1320), (1790, 1320)), label="portfel 0..*", label_pos=0.6)

    # BankSystem: osobne „tory” po prawej stronie, żeby linie się nie krzyżowały.
    d.route(system, instrument, COMPOSE, right(system, 330), right(instrument, 1180),
            ((2330, 330), (2330, 1180)), label="0..*", label_pos=0.95)
    d.route(system, pending, COMPOSE, right(system, 350), right(pending, 690),
            ((2310, 350), (2310, 690)), label="0..*", label_pos=0.9)
    d.route(system, cyclic, COMPOSE, right(system, 370), top(cyclic),
            ((2140, 370),), label="0..*", label_pos=0.9)
    d.route(system, transfer, DEPEND, right(system, 390), top(transfer),
            ((1765, 390),), label="execute_transfer", label_pos=0.6)

    d.vertex(
        "Kolory: żółty = klasa abstrakcyjna (ABC), niebieski = zwykła klasa, "
        "zielony = proste dane (Money, dataclass, enum), szary = klasy pomocnicze.\n"
        "Wszystkie kwoty to obiekty Money, a błędy (BankError, InsufficientFundsError) zgłasza prawie każda klasa "
        "i łapie je menu. Linii do nich nie rysujemy, żeby diagram był czytelny.\n"
        "Nazwy według wersji w Pythonie; klasy i powiązania są takie same w Javie i C++.\n"
        "get_customer i get_accounts mają po dwa warianty: w Javie i C++ to metody przeciążone, "
        "a w Pythonie jedna metoda sprawdza typ argumentu.",
        "text;html=0;whiteSpace=wrap;align=left;fontSize=11;fontStyle=2;",
        40, 1335, 1100, 75,
    )
    return d


def check_routes(d: Diagram) -> list[str]:
    """Zwraca listę odcinków linii, które przechodzą przez klasę inną niż ich koniec."""
    problems = []

    def on_border(cell: str, point: tuple[float, float]) -> bool:
        x, y, w, h = d.geometry[cell]
        px, py = point
        inside = x <= px <= x + w and y <= py <= y + h
        return inside and (px in (x, x + w) or py in (y, y + h))

    for source, target, points in d.routes:
        if not on_border(source, points[0]) or not on_border(target, points[-1]):
            problems.append(f"{source}->{target}: koniec linii nie leży na brzegu klasy")
        for (x1, y1), (x2, y2) in zip(points, points[1:]):
            if x1 != x2 and y1 != y2:
                problems.append(f"odcinek ukośny {source}->{target}: {(x1, y1)} {(x2, y2)}")
            for cell, (x, y, w, h) in d.geometry.items():
                inner = (x + 1, y + 1, x + w - 1, y + h - 1)
                lo_x, hi_x = sorted((x1, x2))
                lo_y, hi_y = sorted((y1, y2))
                if lo_x < inner[2] and hi_x > inner[0] and lo_y < inner[3] and hi_y > inner[1]:
                    problems.append(f"{source}->{target} przechodzi przez {cell}")
    cells = list(d.geometry.items())
    for i, (a, (ax, ay, aw, ah)) in enumerate(cells):
        for b, (bx, by, bw, bh) in cells[i + 1:]:
            if ax < bx + bw and bx < ax + aw and ay < by + bh and by < ay + ah:
                problems.append(f"{a} nachodzi na {b}")
    return problems


# --------------------------------------------------------------------------- przypadki użycia

ACTOR = "shape=umlActor;verticalLabelPosition=bottom;verticalAlign=top;html=0;outlineConnect=0;fontSize=13;"
USE_CASE = "ellipse;whiteSpace=wrap;html=0;fontSize=12;"
LINK = "endArrow=none;html=1;rounded=0;"
INCLUDE = "endArrow=open;endFill=0;dashed=1;html=1;rounded=0;fontSize=10;"
GENERAL = "endArrow=block;endFill=0;endSize=12;html=1;rounded=0;"


def use_case_diagram() -> Diagram:
    d = Diagram("Przypadki użycia", 1300, 1150)
    d.vertex("System bankowy", "rounded=0;whiteSpace=wrap;html=0;verticalAlign=top;fontStyle=1;"
             "fontSize=14;fillColor=none;spacingTop=6;", 240, 20, 1020, 1100)

    user = d.vertex("Użytkownik", ACTOR, 90, 60, 40, 80)
    client = d.vertex("Klient", ACTOR, 40, 520, 40, 80)
    admin = d.vertex("Administrator", ACTOR, 150, 1000, 40, 80)
    d.edge(client, user, GENERAL)
    d.edge(admin, user, GENERAL)

    def uc(text: str, x: int, y: int, w: int = 230) -> str:
        return d.vertex(text, USE_CASE, x, y, w, 50)

    # Użytkownik (ekran startowy): każdy, także osoba, która nie jest jeszcze klientem
    move_time = uc("Przesuń czas", 300, 60)
    register = uc("Zostań nowym klientem", 300, 190)
    for case in (move_time, register):
        d.edge(user, case, LINK)
    # «include»: wykonywane przy każdym przesunięciu dnia (strzałka od bazowego do dołączanego)
    deliver = uc("Dostarcz przelewy zewnętrzne", 640, 40)
    run_cyclic = uc("Wykonaj przelewy cykliczne", 640, 100)
    for target in (deliver, run_cyclic):
        d.edge(move_time, target, INCLUDE, "«include»")
    # «extend»: tylko pod warunkiem (strzałka od rozszerzenia do bazowego)
    interest = uc("Nalicz odsetki (rach. oszczędnościowy)", 960, 70, 270)
    # html=0: etykieta jako zwykły tekst, więc znak nowej linii działa
    d.edge(interest, move_time, INCLUDE.replace("html=1", "html=0"), "«extend»\n{koniec miesiąca}")

    # Klient
    login = uc("Zaloguj się", 300, 250)
    open_acc = uc("Otwórz rachunek (także inwestycyjny)", 300, 330, 260)
    choose_fee = uc("Wybierz opłatę (rach. firmowy)", 640, 330, 250)
    d.edge(choose_fee, open_acc, INCLUDE, "«extend»")
    deposit = uc("Wpłać środki", 300, 410)
    withdraw = uc("Wypłać środki", 300, 480)
    fee = uc("Pobierz opłatę", 980, 560, 200)
    d.edge(withdraw, fee, INCLUDE, "«include»")
    history = uc("Przeglądaj historię (filtr)", 300, 550)
    my_accounts = uc("Przeglądaj swoje rachunki (saldo)", 300, 620, 230)

    transfer = uc("Wykonaj przelew", 640, 560)
    d.edge(transfer, fee, INCLUDE, "«include»")
    t_internal = uc("Przelew wewnętrzny", 560, 680, 180)
    t_external = uc("Przelew zewnętrzny", 760, 680, 180)
    t_instant = uc("Przelew natychmiastowy", 960, 680, 200)
    for t in (t_internal, t_external, t_instant):
        d.edge(t, transfer, GENERAL)

    cyclic_add = uc("Ustaw przelew cykliczny", 300, 760)
    cyclic_list = uc("Przeglądaj przelewy cykliczne", 300, 830)
    cyclic_cancel = uc("Anuluj przelew cykliczny", 300, 900)

    portfolio = uc("Przeglądaj portfel inwestycyjny", 640, 790)
    buy = uc("Kup instrument", 640, 860)
    sell = uc("Sprzedaj instrument", 640, 930)

    for case in (login, open_acc, deposit, withdraw, history, my_accounts, transfer,
                 cyclic_add, cyclic_list, cyclic_cancel, portfolio, buy, sell):
        d.edge(client, case, LINK)

    # Administrator
    price = uc("Zmień cenę instrumentu", 300, 1015)
    d.edge(admin, price, LINK)
    return d


if __name__ == "__main__":
    classes = class_diagram()
    for problem in check_routes(classes):
        print("UWAGA:", problem)
    save("diagram_klas.drawio", classes)
    save("diagram_przypadkow_uzycia.drawio", use_case_diagram())
    print("Zapisano diagram_klas.drawio i diagram_przypadkow_uzycia.drawio")
