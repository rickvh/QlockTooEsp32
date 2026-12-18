import { Component, OnInit, ChangeDetectionStrategy } from '@angular/core';
import { ModeService } from '../mode.service';

@Component({
    selector: 'app-swirl',
    templateUrl: './swirl.component.html',
    styleUrls: ['./swirl.component.scss'],
    changeDetection: ChangeDetectionStrategy.Eager,
    standalone: false
})
export class SwirlComponent implements OnInit {

  constructor(private modeService: ModeService) { }

  ngOnInit(): void {
    this.modeService.setMode('swirl');
  }

}
