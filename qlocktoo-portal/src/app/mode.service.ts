import { Injectable } from '@angular/core';
import { HttpClient } from '@angular/common/http';

@Injectable({
  providedIn: 'root'
})
export class ModeService {
  constructor(private http: HttpClient) {}

  public setMode(mode: 'clock' | 'swirl' | 'ledtest') {
    this.http.post('/api/mode', { mode }).subscribe({
      next: data => console.log(data),
      error: error => console.log(error)
    });
  }
}
