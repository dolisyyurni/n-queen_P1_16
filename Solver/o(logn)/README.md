# N-Queen Algorithm - O (log n)

Menentukan algoritma yang tepat untuk menyelesaikan N-Queens Problem. N-Queens Problem adalah masalah klasik dalam ilmu komputer dan matematika, yaitu menempatkan N buah bidak ratu (queen) pada papan catur berukuran N × N sedemikian rupa sehingga tidak ada dua ratu yang saling menyerang. Dua ratu saling menyerang apabila berada pada baris, kolom, atau diagonal yang sama.

<table align="center" style="margin-top: 1rem; text-align: left; border-collapse: collapse;">
      <tr>
        <td align="center" style="padding: 4px 12px; font-weight: bold;">Nama</td>
        <td align="center" style="padding: 4px 12px;">NIM</td>
      </tr>
      <tr>
        <td style="padding: 4px 12px; font-weight: bold;">Dolisy Febriani Yurni</td>
        <td style="padding: 4px 12px;">M0403241081</td>
      </tr>
      <tr>
        <td style="padding: 4px 12px; font-weight: bold;">Daffa Muhammad Robbani</td>
        <td style="padding: 4px 12px;">M0403241104</td>
      </tr>
      <tr>
        <td style="padding: 4px 12px; font-weight: bold;">Nawra Ghaya Tsabita</td>
        <td style="padding: 4px 12px;">M0403241173</td>
      </tr>
</table>


## Algoritma pada Tiap Kasus

### Normal (`normal-best.cpp`)

Menggunakan **backtracking dengan bit mask** sebagai representasi kolom dan diagonal yang sudah terpakai. Kandidat dipilih per baris, sehingga konflik bisa dicek lewat operasi bit. **Symmetry breaking** membatasi pencarian pada sebagian pola awal, lalu delapan transformasi simetri papan (rotasi dan pencerminan) dipakai untuk membentuk solusi unik.

### Preplaced (`preplaced-best.cpp`)

Menggunakan **constraint propagation** untuk memproses queen yang sudah ditentukan: kotak yang terserang dihapus dari domain baris lain. Setelah itu, **backtracking dengan bit mask** mengisi baris kosong. Sebelum pencarian, heuristik mencoba beberapa orientasi papan dan memilih orientasi dengan estimasi biaya pencarian terendah; jarak antarbaris kosong digunakan untuk menghitung serangan diagonal.

### Holes (`allcase.cpp`)

Menggunakan **backtracking untuk constraint satisfaction problem (CSP)** dengan bit mask. Kotak `H` dikeluarkan dari domain kandidat. Pada setiap langkah, kolom dan diagonal yang sudah terpakai menjadi batasan; **forward checking** memangkas cabang bila baris berikutnya tidak memiliki kandidat. Simetri pencerminan vertikal mengurangi pencarian ketika pola lubang memungkinkan.

### Walled (`allcase.cpp`)

Menggunakan **branch and bound untuk Maximum Independent Set (MIS)**: setiap kotak terbuka adalah kandidat queen, dan dua kotak terhubung bila saling menyerang tanpa terhalang dinding. Solver memecah papan menjadi komponen konflik, memilih garis serang dengan kandidat paling sedikit, lalu memangkas cabang yang tidak dapat menyamai jumlah queen maksimum.
