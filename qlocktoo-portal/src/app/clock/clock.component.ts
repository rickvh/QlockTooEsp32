import { ClockService } from './clock.service';
import { Component, OnInit, ChangeDetectionStrategy } from '@angular/core';
import { ClockConfig } from './clock.config';
import { ModeService } from '../mode.service';


@Component({
    selector: 'app-clock',
    templateUrl: './clock.component.html',
    styleUrls: ['./clock.component.scss'],
    changeDetection: ChangeDetectionStrategy.Eager,
    standalone: false
})
export class ClockComponent implements OnInit {
  config: ClockConfig;

  constructor(private clockService: ClockService, private modeService: ModeService) {
    this.config = this.clockService.getDefault();
    clockService.getConfig().subscribe((config) => this.config = config);
  }

  ngOnInit(): void {
    this.modeService.setMode('clock');
    this.submitToClock();
  }

  onColorChanged(): void {
    this.submitToClock();
  }

  private submitToClock() {
    if (this.config) {
      this.clockService.saveConfig(this.config);
    }
  }
}
