# SPDX-License-Identifier: GPL-3.0-only
"""Hace mods/navtex/src/dsc_paises.h: el pais de cada MID (los tres numeros del MMSI), en espanol y en ingles.
    base/venv/Scripts/python herramientas/dsc_paises.py      (lee base/fuentes/x6100/src/dsc/dsc_mid.c)"""
import re
from pathlib import Path
R = Path(__file__).resolve().parents[1]
ES = """Albania ALBANIA;UAE EMIRATOS ARABES;Afghanistan AFGANISTAN;Antigua and Barbuda ANTIGUA Y BARBUDA;Anguilla ANGUILA;Algeria ARGELIA;American Samoa SAMOA AMERICANA
Azerbaijan AZERBAIYAN;Bosnia and Herzegovina BOSNIA;Belgium BELGICA;Bahrain BAREIN;Bermuda BERMUDAS;Caribbean Netherlands CARIBE HOLANDES;Brazil BRASIL;Bhutan BUTAN;Botswana BOTSUANA
Belarus BIELORRUSIA;Belize BELICE;Canada CANADA;Cocos Islands ISLAS COCOS;DR Congo CONGO R.D.;Central African Rep. CENTROAFRICANA;Switzerland SUIZA;Cote d'Ivoire COSTA DE MARFIL
Cook Islands ISLAS COOK;Cameroon CAMERUN;Cape Verde CABO VERDE;Christmas Island ISLA CHRISTMAS;Cyprus CHIPRE;Czech Republic CHEQUIA;Germany ALEMANIA;Djibouti YIBUTI;Denmark DINAMARCA
Dominican Republic R. DOMINICANA;Egypt EGIPTO;Spain ESPANA;Ethiopia ETIOPIA;Finland FINLANDIA;Fiji FIYI;Falkland Islands ISLAS MALVINAS;Faroe Islands ISLAS FEROE;France FRANCIA;Gabon GABON
United Kingdom REINO UNIDO;Grenada GRANADA;French Guiana GUAYANA FRANCESA;Greenland GROENLANDIA;Guadeloupe GUADALUPE;Equatorial Guinea GUINEA ECUATORIAL;Greece GRECIA;Guinea-Bissau GUINEA-BISAU
Croatia CROACIA;Haiti HAITI;Hungary HUNGRIA;Ireland IRLANDA;Iraq IRAK;Iceland ISLANDIA;Italy ITALIA;Jordan JORDANIA;Japan JAPON;Kenya KENIA;Kyrgyzstan KIRGUISTAN;Cambodia CAMBOYA;Comoros COMORAS
Saint Kitts and Nevis SAN CRISTOBAL;North Korea COREA DEL NORTE;South Korea COREA DEL SUR;Cayman Islands ISLAS CAIMAN;Kazakhstan KAZAJISTAN;Lebanon LIBANO;Saint Lucia SANTA LUCIA;Lithuania LITUANIA
Luxembourg LUXEMBURGO;Latvia LETONIA;Libya LIBIA;Morocco MARRUECOS;Moldova MOLDAVIA;Marshall Islands ISLAS MARSHALL;North Macedonia MACEDONIA NORTE;Myanmar BIRMANIA;Northern Mariana Is. MARIANAS DEL N.
Martinique MARTINICA;Mauritius MAURICIO;Maldives MALDIVAS;Malawi MALAUI;Malaysia MALASIA;New Caledonia NUEVA CALEDONIA;Netherlands PAISES BAJOS;Norway NORUEGA;New Zealand NUEVA ZELANDA
French Polynesia POLINESIA FRAN.;Papua New Guinea PAPUA N. GUINEA;Philippines FILIPINAS;Pakistan PAKISTAN;Poland POLONIA;St Pierre and Miquelon SAN PEDRO;Pitcairn Islands PITCAIRN;Palestine PALESTINA
Palau PALAOS;Qatar CATAR;Reunion REUNION;Romania RUMANIA;Russia RUSIA;Rwanda RUANDA;Saudi Arabia ARABIA SAUDI;Solomon Islands ISLAS SALOMON;Sweden SUECIA;Singapore SINGAPUR
Ascension Island ISLA ASCENSION;Saint Helena SANTA ELENA;Slovenia ESLOVENIA;Slovakia ESLOVAQUIA;Sierra Leone SIERRA LEONA;Suriname SURINAM;South Sudan SUDAN DEL SUR;Sao Tome and Principe SANTO TOME
Syria SIRIA;Eswatini ESUATINI;Turks and Caicos Is. TURCAS Y CAICOS;Adelie Land TIERRA ADELIA;Crozet Archipelago ISLAS CROZET;Kerguelen Islands ISLAS KERGUELEN;St Paul and Amsterdam SAN PABLO Y AMST.
Thailand TAILANDIA;Tajikistan TAYIKISTAN;Timor-Leste TIMOR ORIENTAL;Turkmenistan TURKMENISTAN;Tunisia TUNEZ;Turkey TURQUIA;Trinidad and Tobago TRINIDAD Y TOBAGO;Taiwan TAIWAN;Tanzania TANZANIA;Ukraine UCRANIA
United States ESTADOS UNIDOS;Uzbekistan UZBEKISTAN;Vatican City VATICANO;St Vincent and Gren. SAN VICENTE;British Virgin Islands I. VIRGENES BRIT.;US Virgin Islands I. VIRGENES EEUU;Wallis and Futuna WALLIS Y FUTUNA
South Africa SUDAFRICA;Zimbabwe ZIMBABUE"""
t = re.findall(r'\{ (\d+), "([^"]*)"', (R / "base/fuentes/x6100/src/dsc/dsc_mid.c").read_text(encoding="utf-8"))
nombres = sorted({n for _, n in t}); es = {}
for x in ES.replace("\n", ";").split(";"):
    n = max((n for n in nombres if x.startswith(n + " ")), key=len, default=None); assert n, x
    es[n] = x[len(n) + 1:]
corta = lambda s: s.upper()[:18].strip()
filas = [f'"{corta(es[n]) + "|" if n in es and es[n] != n.upper() else ""}{corta(n)}"' for n in nombres]
sale = ["/* SPDX-License-Identifier: GPL-3.0-only - lo hace herramientas/dsc_paises.py con la lista de MID de x6100_gui (LGPL-2.1-or-later). espanol|ingles, o uno solo si es igual */",
        f"static const char *const pais[{len(filas)}] = {{"] + ["    " + ", ".join(filas[i:i + 5]) + "," for i in range(0, len(filas), 5)] + ["};",
        f"static const struct {{ uint16_t mid; uint8_t p; }} mids[{len(t)}] = {{"]
m = [f"{{{a},{nombres.index(b)}}}" for a, b in t]; assert [int(a) for a, _ in t] == sorted(int(a) for a, _ in t) and len(filas) < 256
sale += ["    " + ",".join(m[i:i + 14]) + "," for i in range(0, len(m), 14)] + ["};", ""]
(R / "mods/navtex/src/dsc_paises.h").write_text("\n".join(sale), encoding="utf-8", newline="\n")
print(len(t), "MID,", len(filas), "paises; sin traducir:", [n for n in nombres if n not in es])
