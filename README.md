[![CI](https://github.com/olteancristi/map-proiect1/actions/workflows/ci.yml/badge.svg)](https://github.com/olteancristi/map-proiect1/actions/workflows/ci.yml)

# Agendă de contacte

Proiect individual la disciplina Metode avansate de programare, anul universitar 2026-2027.

## Autor

- **Nume:** Oltean Cristian-Daniel
- **Grupa:** 2.1
- **Marca:** 15700
- **Tema:** 1 - Agendă de contacte

## Descriere

Aplicația implementează o agendă de contacte care permite gestionarea informațiilor despre persoane prin intermediul unei interfețe HTTP.

Fiecare contact are un identificator unic, un nume, o adresă de email, un număr de telefon și o categorie.

Aplicația permite adăugarea, consultarea, căutarea, filtrarea și ștergerea contactelor, precum și afișarea statisticilor.

Datele sunt stocate în memoria aplicației, iar răspunsurile API sunt transmise în format JSON.

## Funcționalități

- Adăugarea contactelor cu identificatori generați automat.
- Afișarea contactelor în ordine crescătoare după nume și ID.
- Căutarea contactelor după ID.
- Filtrarea după categorie și căutarea textuală.
- Ștergerea contactelor.
- Validarea datelor introduse.
- Prevenirea adreselor de email duplicate, indiferent de majuscule.
- Gestionarea cererilor simultane.
- Afișarea statisticilor pe categorii.
- Resetarea agendei de contacte.

## Tehnologii

- C++20 - limbajul de programare.
- cpp-httplib - implementarea serverului HTTP.
- nlohmann/json - prelucrarea datelor JSON.
- doctest - testare automată.
- CMake - configurarea și compilarea proiectului.
- Docker - containerizarea aplicației.
- GitHub Actions - integrare și livrare continuă.
- GitHub Container Registry (GHCR) - distribuirea imaginii Docker.
- LCOV - măsurarea acoperirii codului prin teste.

## Rulare

### Compilarea și rularea locală

```bash
docker build -t map-proiect .
docker run --rm -p 8080:8080 map-proiect
```

### Rularea imaginii publicate în GHCR

```bash
docker pull ghcr.io/olteancristi/map-proiect1:latest
docker run --rm -p 8080:8080 ghcr.io/olteancristi/map-proiect1:latest
```

Aplicația poate fi accesată la adresa:

http://localhost:8080

Pentru verificarea serviciului:

```bash
curl http://localhost:8080/health
curl http://localhost:8080/version
```

Pe Windows PowerShell se poate utiliza `curl.exe`.

## Testare

Testele pot fi compilate și executate prin următoarele comenzi într-un mediu Linux cu instrumentele necesare instalate:

```bash
cmake -B build -DBUILD_TESTS=ON -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build -j
./build/tests
```

Proiectul conține teste unitare și teste de integrare pentru rutele HTTP.

Rezultatele testării automate:

- 49 de teste în total.
- 41 de teste proprii și 8 teste din șablon.
- 143 de verificări trecute cu succes.
- 0 teste eșuate.
- Acoperirea liniilor de cod: 93,6%.
- Acoperirea funcțiilor: 97,4%.

Raportul de coverage este disponibil ca artefact în GitHub Actions.

## Rutele implementate

| Ruta | Metoda | Descriere |
|---|---|---|
| `/health` | GET | Verifică starea serviciului și timpul de funcționare |
| `/version` | GET | Afișează versiunea, commit-ul și data compilării |
| `/` | GET | Afișează pagina de prezentare a aplicației |
| `/reset` | POST | Golește agenda și resetează identificatorii |
| `/contacts` | POST | Adaugă un contact nou |
| `/contacts` | GET | Afișează lista contactelor |
| `/contacts?category=work` | GET | Filtrează contactele după categorie |
| `/contacts?q=ana` | GET | Caută contacte după text |
| `/contacts/{id}` | GET | Afișează un contact după ID |
| `/contacts/{id}` | DELETE | Șterge un contact după ID |
| `/stats` | GET | Afișează numărul total de contacte și distribuția pe categorii |

## Validarea datelor

- Numele trebuie să conțină între 1 și 50 de caractere.
- Adresa de email trebuie să respecte regulile de validare.
- Adresele de email trebuie să fie unice, indiferent de majuscule.
- Numărul de telefon trebuie să conțină 10 cifre, cu prefixul `+` opțional.
- Categoriile acceptate sunt: `family`, `friends`, `work` și `other`.

## Exemple de utilizare

### Adăugarea unui contact

```bash
curl -X POST http://localhost:8080/contacts \
  -H "Content-Type: application/json" \
  -d '{"name":"Ana Pop","email":"ana@example.com","phone":"0722334455","category":"work"}'
```

### Afișarea contactelor

```bash
curl http://localhost:8080/contacts
```

### Filtrarea contactelor

```bash
curl "http://localhost:8080/contacts?category=work&q=ana"
```

### Căutarea unui contact după ID

```bash
curl http://localhost:8080/contacts/1
```

### Ștergerea unui contact

```bash
curl -X DELETE http://localhost:8080/contacts/1
```

### Afișarea statisticilor

```bash
curl http://localhost:8080/stats
```

## Coduri HTTP

| Cod | Semnificație |
|---|---|
| 200 | Cerere executată cu succes |
| 201 | Contact creat cu succes |
| 204 | Cerere executată cu succes, fără conținut |
| 400 | Date invalide |
| 404 | Resursă inexistentă |
| 409 | Conflict cauzat de un email duplicat |

## Structura proiectului

- `src/main.cpp` - pornirea serverului HTTP.
- `src/app.hpp` - modelul de date, validările și stocarea contactelor.
- `src/routes.hpp` - definirea rutelor HTTP.
- `tests/test_app.cpp` - testele unitare.
- `tests/test_http.cpp` - testele de integrare HTTP.
- `CMakeLists.txt` - configurarea compilării.
- `Dockerfile` - definirea imaginii Docker.
- `.github/workflows/ci.yml` - automatizarea testării și publicării.
- `docs/` - documentația proiectului.

## CI/CD

GitHub Actions execută automat testele la fiecare push pe ramura main.

După trecerea testelor, imaginea Docker este compilată și publicată automat în GitHub Container Registry.

Dacă etapa de testare eșuează, etapa de publicare a imaginii nu este executată.

## Decizii de implementare

- Am ales C++20 conform șablonului proiectului.
- Am utilizat biblioteca cpp-httplib pentru definirea și gestionarea rutelor HTTP.
- Am utilizat biblioteca nlohmann/json pentru prelucrarea datelor în format JSON.
- Am separat logica aplicației, rutele HTTP și pornirea serverului pentru a facilita întreținerea și testarea codului.
- Am ales stocarea contactelor în memorie pentru a respecta cerințele temei.
- Am utilizat un mutex pentru protejarea datelor în cazul cererilor simultane.
- Am utilizat doctest pentru verificarea automată a funcționalităților.
- Am utilizat Docker pentru a permite rularea aplicației într-un mediu independent de sistemul utilizatorului.