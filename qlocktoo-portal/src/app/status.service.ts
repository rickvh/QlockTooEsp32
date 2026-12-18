import { Injectable } from "@angular/core";
import { HttpClient } from "@angular/common/http";
import { Observable } from "rxjs";

export interface Status {
  version: string;
}

@Injectable({
  providedIn: "root"
})
export class StatusService {
  constructor(private http: HttpClient) {}

  public getStatus(): Observable<Status> {
    return this.http.get<Status>("/api/status");
  }
}
