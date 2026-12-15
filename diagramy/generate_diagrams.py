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

    def _id(self) -> str:
        self.next_id += 1
        return f"n{self.next_id}"

    def vertex(self, value: str, style: str, x: int, y: int, w: int, h: int) -> str:
        cell_id = self._id()
        self.cells.append(
            f'<mxCell id="{cell_id}" value={quoteattr(value)} style="{style}" vertex="1" parent="1">'
            f'<mxGeometry x="{x}" y="{y}" width="{w}" height="{h}" as="geometry"/></mxCell>'
        )
        return cell_id

    def edge(self, source: str, target: str, style: str, label: str = "") -> None:
        self.cells.append(
            f'<mxCell id="{self._id()}" value={quoteattr(label)} style="{style}" edge="1" '
            f'parent="1" source="{source}" target="{target}">'
            f'<mxGeometry relative="1" as="geometry"/></mxCell>'
        )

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
INHERIT = "endArrow=block;endFill=0;endSize=12;html=1;rounded=0;edgeStyle=orthogonalEdgeStyle;"
REALIZE = INHERIT + "dashed=1;"
COMPOSE = "startArrow=diamondThin;startFill=1;startSize=14;endArrow=open;endFill=0;html=1;rounded=0;edgeStyle=orthogonalEdgeStyle;"
AGGREGATE = "startArrow=diamondThin;startFill=0;startSize=14;endArrow=open;endFill=0;html=1;rounded=0;edgeStyle=orthogonalEdgeStyle;"
ASSOC = "endArrow=open;endFill=0;html=1;rounded=0;edgeStyle=orthogonalEdgeStyle;"
DEPEND = "endArrow=open;endFill=0;dashed=1;html=1;rounded=0;edgeStyle=orthogonalEdgeStyle;"
LABEL = "fontSize=10;labelBackgroundColor=#ffffff;"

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
    d = Diagram("Diagram klas", 2250, 1500)

    console = uml_class(d, "ConsoleApp", 40, 40, 300, [
        "- _system: BankSystem",
        "- _customer: Customer | None",
    ], [
        "+ run(): None",
        "- _run_menu(header, options, exit_label)",
        "- _make_transfer(transfer_class: type[Transfer], get_targets)",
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
        "+ get_customer(flag: bool)  {TypeError}",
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

    money = uml_class(d, "Money", 1240, 40, 260, [
        "- _grosze: int  {>= 0, niezmienne}",
    ], [
        "+ parse(text: str): Money  {classmethod}",
        "+ is_zero(): bool",
        "+ __add__ / __sub__(other: Money): Money",
        "+ __mul__ / __floordiv__(n: int): Money",
        "+ __eq__ / __lt__ / __hash__",
        "+ __str__(): str",
    ], stereotype="value object", fill=DATA_FILL)

    bank_error = uml_class(d, "BankError", 1560, 40, 200, [], [], stereotype="exception", fill=OTHER_FILL)
    funds_error = uml_class(d, "InsufficientFundsError", 1560, 160, 200, [], [], stereotype="exception", fill=OTHER_FILL)
    d.edge(funds_error, bank_error, INHERIT)

    instrument = uml_class(d, "Instrument", 1820, 40, 240, [
        "- _symbol: str",
        "- _name: str",
        "- _price: Money",
    ], [
        "+ price: Money  {property, setter}",
    ])

    bank = uml_class(d, "Bank", 40, 420, 300, [
        "- _name: str",
        "- _customers: Repository[Customer]",
    ], [
        "+ add_customer(customer): None",
        "+ get_accounts(): list[BankAccount]",
    ])

    customer = uml_class(d, "Customer", 420, 420, 400, [
        "- _id: int",
        "- _first_name: str",
        "- _last_name: str",
        "- _bank: Bank",
        "- _accounts: list[BankAccount]",
    ], [
        "+ full_name: str  {property}",
        "+ accounts: list[BankAccount]  {property, kopia}",
        "+ open_account(account_class, *args): BankAccount",
    ])

    account = uml_class(d, "BankAccount", 420, 700, 400, [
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

    personal = uml_class(d, "PersonalAccount", 40, 1120, 190, [], ["+ type_name: str"])
    savings = uml_class(d, "SavingsAccount", 250, 1120, 210, [], ["+ type_name: str", "+ end_of_month(day): None"])
    business = uml_class(d, "BusinessAccount", 480, 1120, 190, [], ["+ type_name: str", "+ __str__(): str"])
    investment = uml_class(d, "InvestmentAccount", 690, 1120, 300, [
        "- _portfolio: dict[Instrument, int]",
    ], [
        "+ type_name: str",
        "+ buy(day, instrument, quantity): None",
        "+ sell(day, instrument, quantity): None",
        "+ get_portfolio_value(): Money",
    ])
    for sub in (personal, savings, business, investment):
        d.edge(sub, account, INHERIT)

    fee_policy = uml_class(d, "FeePolicy", 900, 760, 260, [], [
        "+ calculate_fee(amount: Money): Money {abstract}",
    ], stereotype="ABC / strategia", abstract=True, fill=ABSTRACT_FILL)
    no_fee = uml_class(d, "NoFee", 1040, 1120, 150, [], ["+ calculate_fee(amount)"])
    fixed_fee = uml_class(d, "FixedFee", 1210, 1120, 170, ["- _fee: Money"], ["+ calculate_fee(amount)"])
    percent_fee = uml_class(d, "PercentFee", 1400, 1120, 170, ["- _percent: int"], ["+ calculate_fee(amount)"])
    for sub in (no_fee, fixed_fee, percent_fee):
        d.edge(sub, fee_policy, INHERIT)

    transaction = uml_class(d, "Transaction", 1240, 420, 260, [
        "+ day: int",
        "+ kind: TransactionType",
        "+ amount: Money",
        "+ description: str",
    ], [
        "+ is_income: bool  {property}",
    ], stereotype="dataclass(frozen)", fill=DATA_FILL)
    tx_type = uml_class(d, "TransactionType", 1240, 640, 200, [
        "DEPOSIT", "WITHDRAWAL", "FEE",
    ], [], stereotype="enum", fill=DATA_FILL)
    d.edge(transaction, tx_type, ASSOC, "kind")

    transfer = uml_class(d, "Transfer", 1620, 380, 330, [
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
    internal = uml_class(d, "InternalTransfer", 1560, 760, 200, [], ["+ __init__(...)  {ten sam bank}", "+ name: str"])
    external = uml_class(d, "ExternalTransfer", 1780, 760, 190, [], ["+ __init__(...)  {inny bank}", "+ name: str", "+ delivery_delay(): int  {1}"])
    instant = uml_class(d, "InstantTransfer", 1990, 760, 190, [], ["+ name: str", "+ extra_fee(): Money  {5 zł}"])
    for sub in (internal, external, instant):
        d.edge(sub, transfer, INHERIT)

    cyclic = uml_class(d, "CyclicTransfer", 1620, 960, 300, [
        "- _transfer: Transfer",
        "- _interval_days: int",
        "- _next_day: int",
    ], [
        "+ is_due(day): bool",
        "+ schedule_next(): None",
    ])
    pending = uml_class(d, "PendingDelivery", 1960, 960, 200, [
        "+ transfer: Transfer",
        "+ day: int",
    ], [], stereotype="dataclass(frozen)", fill=DATA_FILL)

    # Relacje
    d.edge(console, system, ASSOC, "używa")
    d.edge(system, bank, COMPOSE, "0..*" )
    d.edge(system, customer, COMPOSE, "0..*")
    d.edge(system, instrument, COMPOSE, "0..*")
    d.edge(system, cyclic, COMPOSE, "0..*")
    d.edge(system, pending, COMPOSE, "0..*")
    d.edge(system, repository, DEPEND, "«use»")
    d.edge(bank, customer, AGGREGATE, "0..*")
    d.edge(customer, account, COMPOSE, "1..*")
    d.edge(account, customer, ASSOC, "owner")
    d.edge(account, fee_policy, COMPOSE, "1")
    d.edge(account, transaction, COMPOSE, "historia 0..*")
    d.edge(investment, instrument, ASSOC, "portfel 0..*")
    d.edge(transfer, account, ASSOC, "source, target")
    d.edge(cyclic, transfer, COMPOSE, "1")
    d.edge(pending, transfer, ASSOC, "1")
    d.edge(system, transfer, DEPEND, "execute_transfer")

    d.vertex(
        "Kolory: żółty = klasa abstrakcyjna (ABC), niebieski = klasa konkretna, "
        "zielony = dataclass / enum / obiekt wartości, szary = pomocnicze.\n"
        "Wszystkie kwoty to obiekty Money (powiązania z Money pominięto dla czytelności).",
        "text;html=0;whiteSpace=wrap;align=left;fontSize=11;fontStyle=2;",
        40, 1330, 900, 40,
    )
    return d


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
    save("diagram_klas.drawio", class_diagram())
    save("diagram_przypadkow_uzycia.drawio", use_case_diagram())
    print("Zapisano diagram_klas.drawio i diagram_przypadkow_uzycia.drawio")
