import { NetworkComponent } from './network/network.component';
import { BrowserModule } from '@angular/platform-browser';
import { NgModule } from '@angular/core';
import { FormsModule, ReactiveFormsModule } from '@angular/forms';
import { MatButtonModule } from '@angular/material/button';
import { MatCheckboxModule } from '@angular/material/checkbox';
import { MatExpansionModule } from '@angular/material/expansion';
import { MatFormFieldModule } from '@angular/material/form-field';
import { MatInputModule } from '@angular/material/input';
import { provideHttpClient, withInterceptorsFromDi, withXhr } from '@angular/common/http';
import { MatSlideToggleModule } from '@angular/material/slide-toggle';
import { AppRoutingModule } from './app-routing.module';
import { AppComponent } from './app.component';
import { ClockComponent } from './clock/clock.component';
import { SwirlComponent } from './swirl/swirl.component';
import { DrawComponent } from './draw/draw.component';
import { NoopAnimationsModule } from '@angular/platform-browser/animations';
import { ImageComponent } from './image/image.component';
import { ColorpickerComponent } from './colorpicker/colorpicker.component';

@NgModule({ declarations: [
        AppComponent,
        ClockComponent,
        SwirlComponent,
        DrawComponent,
        NetworkComponent,
        ImageComponent,
        ColorpickerComponent
    ],
    bootstrap: [AppComponent], imports: [BrowserModule,
        FormsModule,
        MatInputModule,
        NoopAnimationsModule,
        AppRoutingModule,
        MatButtonModule,
        MatCheckboxModule,
        MatExpansionModule,
        MatSlideToggleModule,
        MatFormFieldModule,
        ReactiveFormsModule], providers: [provideHttpClient(withXhr(), withInterceptorsFromDi())] })
export class AppModule { }
