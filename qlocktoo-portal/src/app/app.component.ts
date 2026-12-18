import { Component, ChangeDetectionStrategy, OnInit, ChangeDetectorRef } from "@angular/core";
import { FRONTEND_VERSION } from "../environments/version";
import { StatusService } from "./status.service";

@Component({
    selector: "app-root",
    templateUrl: "./app.component.html",
    styleUrls: ["./app.component.scss"],
    changeDetection: ChangeDetectionStrategy.Eager,
    standalone: false
})
export class AppComponent implements OnInit {
  title = "qlocktoo-portal";
  frontendVersion = FRONTEND_VERSION;
  backendVersion = "unknown";

  constructor(private status: StatusService, private cdr: ChangeDetectorRef) {}

  ngOnInit() {
    this.status.getStatus().subscribe({
      next: s => {
        this.backendVersion = s.version;
        this.cdr.markForCheck();
      },
      error: () => {}
    });
  }
}
